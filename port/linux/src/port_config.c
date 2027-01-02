/*
PORT_CONFIG.C

The native ports' settings (port_config.h), parsed with tomlc17
(port/third_party/tomlc17). Every setting is in the table below with its
type, default, the HALO_* environment variable that overrides it and the
comment written into a new file. The file is read once, on the first
question; unknown keys and values of the wrong type are reported in the log
and the defaults used instead. A new file has every setting commented out at
its default, so that a later version's default reaches it; a setting is
written as a value only when the player chooses one (config_write). Once
the file exists only those lines, the settings a newer version adds and an
older file's layout (config_version) are changed in it, so that the player's
edits and comments stay.

The original Xbox builds this file too (warthog-xbox's port/xbox/build.py, HALO_XBOX_CONSOLE):
its D:\config.toml beside default.xbe has the settings marked for it, read
and written with the C runtime's files in place of SDL's; it has no
environment, and a setting not marked for it reads as empty, 0 or false, as
it did before the console had the file.
*/

#include "platform.h"
#include "port_config.h"
#include "network_gate.h"
#include "halo_port_limits.h"
#include "posix.h"
#if !defined(HALO_ANDROID) && !defined(HALO_WEB)
/* (the command line: --config, --server, --probe...) */
#include "posix_server.h"
#endif
#if !defined(HALO_ANDROID) && !defined(HALO_XBOX_CONSOLE)
#include "packaged_install.h"
#endif

#include <time.h>
#include "tomlc17.h"

#ifndef HALO_XBOX_CONSOLE
#include <SDL3/SDL.h>
#endif
#include <ctype.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <unistd.h>

#ifdef HALO_SWITCH_CONSOLE
/* the guest's write is not on the card until the host commits it
(port/switch/host/host_main.c) */
void host_storage_commit(void);
#endif
#endif

#ifdef HALO_XBOX_CONSOLE
/* (the console's C runtime's) */
#define SDL_strncasecmp _strnicmp
#endif

/* ---------- the settings */

enum config_type
{
	_config_boolean,
	_config_integer,
	_config_real,
	_config_string,
};

/* how the setting's environment variable sets it */
enum config_environment
{
	/* the variable's text is the value ("0", "false", "no" and "off" are
	false for a boolean) */
	_environment_value,
	/* the variable being set makes it true */
	_environment_set_is_true,
	/* the variable being set makes it false */
	_environment_set_is_false,
};

/* the builds a setting means something in, and is written for */
enum
{
	_platform_desktop = 1,
	_platform_android = 2,
	_platform_all = _platform_desktop | _platform_android,
	/* (of the desktop builds, only Windows) */
	_platform_windows = 4,
	/* (the web build, which has the desktop's settings, and these) */
	_platform_web = 8,
	/* the original Xbox (port/xbox): not in _platform_all, each of its
	settings marked for it */
	_platform_xbox = 16,
	/* (a dedicated server's, of the Linux and Windows builds: written into
	config.toml only in server mode; OpenCE's 16, the Xbox's here). The
	same bit marks, for ChupathingyCE's dedicated server (HALO_SERVER), a
	desktop build: of the desktop settings, the ones it writes in a new
	file, those it reads (the network, the game list, the bomb games, its
	folders and logs). The others, the display, the sound, the controls and
	the like, are left out of its file; an older file's lines and the
	environment still set them, as before (config_setting_written). (port,
	this fork: OpenCE's server.* settings have it alone, ChupathingyCE's
	server ones with _platform_all; ChupathingyCE's 32 too) */
	_platform_server = 32,
	/* the consoles on the shared GL layer (HALO_CONSOLE_GL_LAYER: the Xbox
	360, the Wii U), as well as their desktop or Windows settings: the
	console settings they share with the original Xbox (ChupathingyCE's 16:
	this fork's 16 and 32 are taken) */
	_platform_console_gl = 64,
	_platform_when_used = 256,
	_platform_unlisted = 512,
	_platform_old = 128, /* read existing values without generating new entries */
};

struct config_setting
{
	const char *name;
	enum config_type type;
	/* as it is written in the file */
	const char *default_value;
	/* NULL: none, for a setting the Android app reads from the file itself,
	or one only the console has */
	const char *environment;
	enum config_environment environment_style;
	unsigned platforms;
	const char *comment;
};

/* macOS starts in a window, as its games do */
#ifdef __APPLE__
#define DEFAULT_FULLSCREEN "false"
#else
#define DEFAULT_FULLSCREEN "true"
#endif

/* macOS's audio cuts out with SDL's 512-frame buffer when the mixer is late
(a 10.6 ms budget at 48 kHz); 2048 frames (43 ms) rides that out. On
Android each callback is handed to a thread that can run the guest
(port/android/host/host_sdl.c): 512 left it too little time and the menus'
music broke up, which 1024 (21 ms) does not. Elsewhere 512 keeps the
latency low. */
#ifdef __APPLE__
#define DEFAULT_AUDIO_BUFFER_FRAMES "2048"
#elif defined(HALO_ANDROID) && !defined(HALO_BROWSER)
#define DEFAULT_AUDIO_BUFFER_FRAMES "1024"
#else
#define DEFAULT_AUDIO_BUFFER_FRAMES "512"
#endif

/* crouching's keys (in a browser C alone: a page cannot keep Ctrl+W, Ctrl+S or
Ctrl+D, which moving and crouching would press, from the browser) */
#ifdef HALO_WEB
#define CROUCH_KEYS "\"C\""
#else
#define CROUCH_KEYS "\"Left Ctrl, C\""
#endif

/* Headphone 3D (the Xbox's HRTF, dsound_sdl.c), on as the original Xbox
had it: its DirectSound filtered every 3D voice through its HRTFs, on TV
stereo too (DirectSoundUseFullHRTF). Surround output ignores it. A
console's build keeps it off: the original Xbox has its own hardware path,
and the others have not been tried with it. */
#ifdef HALO_CONSOLE
#define DEFAULT_AUDIO_HRTF "\"off\""
#else
#define DEFAULT_AUDIO_HRTF "\"on\""
#endif

/* The 3D view's anti-aliasing and the objects' shadow maps: the sharpest
picture the builds' computers draw comfortably, with the look kept
(multisampling smooths only the edges of what is drawn; a larger shadow map
only the steps along a shadow's edge, its blur widened to keep it as soft).
The 64-bit desktop builds take 2 samples a pixel (on an M4 at 1920x1080,
0.4 ms a frame more; 4 samples cost three times that, which a large display
multiplies) and 256 (about nothing); the 32-bit builds, for older
computers, and Android, whose picture is 480 lines, 256 and no
anti-aliasing. The server draws nothing: the Xbox's. */
#if defined(HALO_SERVER)
#define DEFAULT_ANTI_ALIASING "\"off\""
#define DEFAULT_SHADOW_RESOLUTION "128"
#elif defined(HALO_64BIT) && !defined(HALO_ANDROID)
#define DEFAULT_ANTI_ALIASING "\"msaa2x\""
#define DEFAULT_SHADOW_RESOLUTION "256"
#else
#define DEFAULT_ANTI_ALIASING "\"off\""
#define DEFAULT_SHADOW_RESOLUTION "256"
#endif

/* Internet play's port when hosting (p2p_host_port.h): Halo's own, 2302,
on the desktop and Android, so that a player can forward it on their router;
a joiner keeps a random one. The consoles and the dedicated server keep a
random port (0), as before. */
#if defined(HALO_SERVER) || defined(HALO_XBOX_CONSOLE) || defined(HALO_CONSOLE_GL_LAYER) || \
	defined(HALO_SWITCH_CONSOLE)
#define DEFAULT_TUNNEL_PORT "0"
#else
#define DEFAULT_TUNNEL_PORT "2302"
#endif

/* update.channel's default is the build's own channel: a release's
"release", a test build's "testing", a nightly's "nightly" (tools/version.py
gives HALO_UPDATE_CHANNEL only to those two), so a test build keeps getting
test builds until its player picks Release. A new setting: nobody has
chosen it, so nothing is asked (config_new_defaults_pending). */
#ifdef HALO_UPDATE_CHANNEL
#define UPDATE_CHANNEL_DEFAULT "\"" HALO_UPDATE_CHANNEL "\""
#else
#define UPDATE_CHANNEL_DEFAULT "\"release\""
#endif

/* A game you host starts with only you by default (the older
debug.solo_game, from Mootjuh, was the same setting: config_renamed). The
dedicated server keeps waiting for a second player: it never needs this. */
#ifdef HALO_SERVER
#define DEFAULT_START_ALONE "false"
#else
#define DEFAULT_START_ALONE "true"
#endif

/* The particles, and the dynamic lights that light the level: the consoles
keep fewer (the Switch's particles, HALO_CONSOLE_PARTICLE_TICKS and
HALO_CONSOLE_LIGHT_LIMITS); the desktop has the Xbox's look, unlimited */
#if defined(HALO_CONSOLE_PARTICLE_LIMIT)
#define DEFAULT_PARTICLE_LIMIT HALO_CONSOLE_PARTICLE_LIMIT
#elif defined(HALO_SWITCH_CONSOLE)
#define DEFAULT_PARTICLE_LIMIT "2048"
#else
#define DEFAULT_PARTICLE_LIMIT "4096"
#endif
#ifdef HALO_CONSOLE_PARTICLE_TICKS
#define DEFAULT_PARTICLE_TICKS "true"
#else
#define DEFAULT_PARTICLE_TICKS "false"
#endif
#ifdef HALO_CONSOLE_LIGHT_LIMITS
#define DEFAULT_DYNAMIC_LIGHT_LIMIT "8"
#define DEFAULT_SPECULAR_LIGHT_LIMIT "2"
#else
#define DEFAULT_DYNAMIC_LIGHT_LIMIT "0"
#define DEFAULT_SPECULAR_LIGHT_LIMIT "0"
#endif

/* the lines Android and the Switch draw (port/linux/src/d3d8_gl.c; the
Switch's deko3d renderer, port/switch/guest/d3d8_dk.c): the game's own 480 on
a phone, a handheld console's own 720 on the Switch, which has no "native" */
#ifdef HALO_SWITCH_CONSOLE
#define DEFAULT_RESOLUTION_LIMIT "\"720\""
#define RESOLUTION_LIMIT_HELP \
	"How many lines the game draws. The picture is scaled up to the screen.\n" \
	"\"480\" is the game's own. \"720\", \"900\", \"1080\" or any number between\n" \
	"also work. It never goes past what the console shows: 1280x720 in\n" \
	"handheld, 1920x1080 docked. Changes at once."
#else
#define DEFAULT_RESOLUTION_LIMIT "\"480\""
#define RESOLUTION_LIMIT_HELP \
	"How many lines the game draws. The picture is scaled up to the display.\n" \
	"\"480\" is the game's own. \"720\", \"900\", \"1080\" or any number between\n" \
	"also work. \"native\" uses the display's own. It never goes past what the\n" \
	"display has. More is sharper and uses more battery. Changes at once."
#endif

/* display.resolution_scaling's default: on Android the Xbox's 480 lines, which
a phone's GPU draws with time to spare, elsewhere the window's resolution */
#ifdef HALO_ANDROID
#define RESOLUTION_SCALING "\"original\""
#else
#define RESOLUTION_SCALING "\"native\""
#endif

/* The help of a few settings the dedicated server writes, where the game's
speaks to a player: the server's own words for them */
#ifdef HALO_SERVER
#define ONLINE_HELP \
	"Host games over the internet with invite links. false keeps the\n" \
	"server to the local network."
#define HOST_CHEATS_HELP \
	"Lets the debug telnet console (debug.telnet_console) change a PUBLIC\n" \
	"internet game while players are in it. Off by default. The sv_\n" \
	"commands are not affected."
#define HOST_CONSOLE_OBJECTS_HELP \
	"How many objects the debug telnet console may make in each game\n" \
	"(cheat_all_vehicles, object_create, ...); past it they are refused.\n" \
	"0: no limit."
#define PUBLIC_LOBBY_HELP \
	"List the server's public games in the in-game Server Browser.\n" \
	"HALO_DEDICATED_PUBLIC decides whether a game is public. false keeps\n" \
	"even public games out of the browser."
#define DATA_ROOT_HELP \
	"The data folder, which holds maps/ and playlists/. Leave it empty for\n" \
	"the working folder. Use single quotes for Windows paths, like\n" \
	"'C:\\Servers\\Halo'."
#else
#define ONLINE_HELP \
	"Turn off public listings and automatic internet requests. System Link,\n" \
	"Direct IP and explicitly requested updates remain available."
#define HOST_CHEATS_HELP \
	"Lets your console and cheats change a PUBLIC internet game you host\n" \
	"while others are in it. Off by default; when on, Online Games shows\n" \
	"\"Host cheats on\" for your game. LAN games, private games and games\n" \
	"with a password always allow them."
#define HOST_CONSOLE_OBJECTS_HELP \
	"How many objects your console and cheats may make in each network game\n" \
	"you host (cheat_all_vehicles, object_create, ...); past it they are\n" \
	"refused. 8 while an original Xbox plays. 0: no limit."
#define PUBLIC_LOBBY_HELP \
	"List public games in Online Games (the Server Browser in the Gearbox\n" \
	"menus), and show others' games there."
#define DATA_ROOT_HELP \
	"The folder that holds the maps folder. Leave it empty for the working\n" \
	"folder and its assets folder. Use single quotes for Windows paths, like\n" \
	"'C:\\Games\\Halo'."
#endif

/* Forge (game.forge) on by default on the computers since v0.9.3: FORGE in
the Multiplayer menu. The consoles and the server keep it off */
#if defined(CONSOLE_DEFAULTS) || defined(HALO_SERVER)
#define DEFAULT_FORGE "false"
#else
#define DEFAULT_FORGE "true"
#endif

/* The settings, by section in the order the file has them (config_sections),
each section's everyday ones first. A setting's comment is its help text in
the file, and on the setup screen: short plain sentences, what it does and
what its values mean. */
static const struct config_setting config_settings[] =
{
	/* ---- display */
	{ "display.mode", _config_string, "\"\"", "HALO_DISPLAY_MODE", _environment_value, _platform_desktop,
		"How Fractum Halo shows: \"fullscreen\", \"borderless\" or \"windowed\".\n"
		"Leave it empty to use display.fullscreen.\n"
		"F11 switches between a window and the full screen." },
	{ "display.fullscreen", _config_boolean, DEFAULT_FULLSCREEN, "HALO_FULLSCREEN", _environment_value, _platform_desktop,
		"Used when display.mode is empty. true starts borderless.\n"
		"false starts in a window. F11 switches." },
	{ "display.resolution", _config_string, "\"native\"", "HALO_RESOLUTION", _environment_value, _platform_desktop,
		"The resolution in fullscreen and borderless. \"native\" uses the\n"
		"display's own. Or give a size, like \"1920x1080\". The smallest is 640x480." },
#if defined(HALO_HALO2)
	/* (Halo 2 mode's HUD SIZE: h2_hud.c's h2_hud_user_scale, h2_menu.c's
	Video Setup) */
	{ "display.hud_safe_zone", _config_string, "\"xbox\"", "HALO_HUD_SAFE_ZONE", _environment_value,
		_platform_all | _platform_xbox,
		"How far the HUD sits from the screen's edges: \"xbox\" (48 and 36\n"
		"in, as on the Xbox), \"pc\" (8 in, as Halo PC), \"auto\" (the Xbox's\n"
		"alone, Halo PC's in split screen) or two numbers, \"24 18\" (8 to\n"
		"48 across, 8 to 36 down). As Chimera's chimera_safe_zones. Other\n"
		"than \"xbox\", each split screen view's crosshair and aim are in\n"
		"its middle." },
	{ "display.hud_scale", _config_real, "1.0", "HALO_HUD_SCALE", _environment_value,
		_platform_all | _platform_when_used,
		"Halo 2 mode only: the HUD's size, 0.5 to 2. 1 is Halo 2's own. The\n"
		"HUD size choice in Halo 2's video settings sets 1.2 (large), 1\n"
		"(medium) or 0.8 (small). Changes at once." },
	/* (Halo 2 mode's Brightness: h2_menu.c's Video Setup; no renderer reads
	it yet, so the picture is drawn as before) */
	{ "display.brightness", _config_integer, "5", "HALO_BRIGHTNESS", _environment_value,
		_platform_all | _platform_when_used,
		"Halo 2 mode only: the Brightness choice in Halo 2's video settings,\n"
		"1 to 10. 5, the default, is the picture as drawn. Only kept and shown\n"
		"for now: it doesn't change the picture yet." },
#endif
	{ "display.refresh_rate", _config_real, "0.0", "HALO_REFRESH_RATE", _environment_value, _platform_desktop,
		"Fullscreen's refresh rate in Hz (the nearest the display has at the\n"
		"resolution). 0 keeps the display's own. Windows and X11 only: Wayland,\n"
		"XWayland, gamescope and the Mac keep their own." },
	{ "display.window_size", _config_string, "\"\"", "HALO_WINDOW_SIZE", _environment_value, _platform_desktop,
		"The window's size, like \"1920x1080\". The smallest is 640x480.\n"
		"Leave it empty to use display.window_scale." },
	{ "display.window_scale", _config_integer, "2", "HALO_WINDOW_SCALE", _environment_value, _platform_desktop,
		"Used when display.window_size is empty. The window's size as a\n"
		"multiple of 640x480. 2 is 1280x960." },
	{ "display.resolution_scaling", _config_string, RESOLUTION_SCALING, "HALO_RESOLUTION_SCALING", _environment_value,
		_platform_all,
		"\"native\" draws at the window's resolution (fullscreen, the display's or\n"
		"display.resolution; on Android, the display's); \"75%\", \"50%\" or \"25%\"\n"
		"draw that part of it each way and scale it up; \"original\" draws the\n"
		"Xbox's 480 lines (640x480; on Android, at the display's shape) and\n"
		"scales them up, as Android does unless this is set." },
#if defined(HALO_ANDROID) || defined(HALO_SWITCH_CONSOLE)
	{ "display.resolution_limit", _config_string, DEFAULT_RESOLUTION_LIMIT, "HALO_RESOLUTION_LIMIT", _environment_value,
		_platform_android, RESOLUTION_LIMIT_HELP },
#endif
	{ "display.screen_width", _config_integer, "0", "HALO_SCREEN_WIDTH", _environment_value, _platform_android,
		"The picture's width in columns. 0 matches the display. 640 is 4:3." },
	{ "display.round_screen", _config_string, "\"auto\"", "HALO_ROUND_SCREEN", _environment_value, _platform_android,
		"A round display (a watch's): \"auto\" (as the system says), \"on\" or \"off\".\n"
		"On one, the HUD is laid out inside the circle." },
#if defined(HALO_ANDROID) && !defined(HALO_SWITCH_CONSOLE)
	/* (the Switch's own is below; port/linux/src/d3d8_gl.c) */
#endif
	{ "display.vsync", _config_boolean, "true", "HALO_NO_VSYNC", _environment_set_is_false, _platform_all,
		"Wait for the display between frames (V-Sync)." },
	{ "display.opensauce_effects", _config_boolean, "true", "HALO_OPENSAUCE_EFFECTS", _environment_value,
		_platform_all,
		"Draw the look an OpenSauce map carries (SPV3's): its post-processing\n"
		"(bloom, tone mapping, depth of field, ambient occlusion, visor and the\n"
		"rest), and its model shaders' normal and specular maps and its BSPs'\n"
		"directional lightmaps (the bgfx renderer). Only maps that have them\n"
		"change; false draws them without, for performance." },
	{ "display.opensauce_weapon_forward", _config_real, "0.0", "HALO_OPENSAUCE_WEAPON_FORWARD", _environment_value,
		_platform_all,
		"On an OpenSauce map, move your weapon and arms forward (or back, below\n"
		"0) by this many world units, -1 to 1, as OpenSauce's weapon position\n"
		"did. Only how it looks changes. 0 leaves it where the map has it." },
	{ "display.opensauce_weapon_right", _config_real, "0.0", "HALO_OPENSAUCE_WEAPON_RIGHT", _environment_value,
		_platform_all,
		"On an OpenSauce map, move your weapon and arms right (or left, below 0)\n"
		"by this many world units, -1 to 1. Only how it looks changes." },
	{ "display.opensauce_weapon_up", _config_real, "0.0", "HALO_OPENSAUCE_WEAPON_UP", _environment_value,
		_platform_all,
		"On an OpenSauce map, move your weapon and arms up (or down, below 0)\n"
		"by this many world units, -1 to 1. Only how it looks changes." },
	{ "display.opensauce_motion_blur", _config_boolean, "false", "HALO_OPENSAUCE_MOTION_BLUR", _environment_value,
		_platform_all,
		"On an OpenSauce map, blur the view as the camera moves, as OpenSauce's\n"
		"motion blur did (the OpenGL and bgfx renderers). Off at first." },
	{ "display.opensauce_motion_blur_amount", _config_real, "1.0", "HALO_OPENSAUCE_MOTION_BLUR_AMOUNT",
		_environment_value, _platform_all,
		"How strong display.opensauce_motion_blur is, 0 to 5. 1 is OpenSauce's\n"
		"own." },
	/* (the two display.opensauce_effects took the place of, until v0.9.3:
	read while it isn't set, config_opensauce_effects) */
	{ "display.opensauce_post_processing", _config_boolean, "true", "HALO_OPENSAUCE_POST_PROCESSING",
		_environment_value, _platform_desktop | _platform_old,
		"Draw the post-processing an OpenSauce map carries (SPV3's look: its\n"
		"bloom, tone mapping, depth of field, ambient occlusion, visor and the\n"
		"rest of its effects), with the OpenGL renderer. Only maps that have it\n"
		"change; false draws them without it, for performance." },
	{ "display.opensauce_shaders", _config_boolean, "true", "HALO_OPENSAUCE_SHADERS", _environment_value,
		_platform_desktop | _platform_old,
		"Draw the shader extensions an OpenSauce map's model shaders carry\n"
		"(SPV3's look: their normal maps, detail normal maps, specular maps\n"
		"and specular lighting), lit for each pixel, and their BSPs'\n"
		"directional lightmaps, with the bgfx renderer.\n"
		"Only maps that have them change; false draws them without, as the\n"
		"OpenGL renderer does. Read as a map loads." },
	{ "tuning.particle_thinning", _config_integer, "1", "HALO_PARTICLE_THINNING", _environment_value,
		_platform_all | _platform_xbox,
		"Draw one in this many of the loose particles in the world: sparks,\n"
		"debris, dust and the puffs of explosions, from 1 to 4. 1 draws every\n"
		"one, as the Xbox. Particles on a weapon, player or vehicle are always\n"
		"drawn. In a network game you never see fewer than the Xbox would.\n"
		"Changes at once." },
	{ "tuning.effects", _config_string, "\"full\"", "HALO_TUNING_EFFECTS", _environment_value,
		_platform_all | _platform_xbox,
		"\"full\" draws every pass, as the Xbox. \"reduced\" leaves out the\n"
		"shine of lights, metal and water, mirrors and the grass on the ground.\n"
		"\"minimal\" also leaves out decals, rain and snow. Lens flares and\n"
		"contrails are always drawn, and in a network game the grass, rain and\n"
		"snow too. Changes at once." },
	{ "tuning.shadow_pixels", _config_integer, "30", "HALO_SHADOW_PIXELS", _environment_value,
		_platform_all | _platform_xbox,
		"How big an object must look, in pixels across, to cast a shadow, from\n"
		"30 to 400. 30 is the Xbox's. Higher keeps the shadows of near objects\n"
		"only. Changes at once." },
	{ "tuning.object_cull_pixels", _config_integer, "0", "HALO_OBJECT_CULL_PIXELS", _environment_value,
		_platform_all | _platform_xbox,
		"Leave out objects that look smaller than this, in pixels across,\n"
		"before they are lit, from 0 to 16. 0 draws every one, as the Xbox.\n"
		"Players, AI, vehicles, shots and grenades are always drawn. In a\n"
		"network game only debris is left out: never weapons, power-ups or\n"
		"cover. Changes at once." },
#if (!defined(__APPLE__) || defined(HALO_IOS)) && !defined(HALO_BROWSER)
	{ "tuning.present_mode", _config_string, "\"vblank\"", "HALO_PRESENT_MODE", _environment_value,
		_platform_all,
		"With V-Sync on: \"vblank\" waits for the display before every frame.\n"
		"\"adaptive\" presents late frames immediately where supported by OpenGL or Vulkan.\n"
		"May tear. VRR and Direct3D retain normal V-Sync." },
#endif
	{ "display.max_fps", _config_integer, "0", "HALO_MAX_FPS", _environment_value, _platform_all,
		"The frame rate limit when V-Sync is off. 0 is twice the display's\n"
		"refresh rate. -1 is no limit. No limit can hang some Intel graphics,\n"
		"and it heats up a phone. Under gamescope (the Steam Deck's Game Mode),\n"
		"the display's refresh rate or a whole fraction of it (60 at 60 Hz, or\n"
		"30) keeps the frames in step with the display, as V-Sync does." },
	{ "display.menu_max_fps", _config_integer, "0", "HALO_MENU_MAX_FPS", _environment_value, _platform_desktop,
		"Frame rate cap for the main menu and lobby. 0 follows the display's\n"
		"refresh rate. -1 follows game settings. A lower game limit still applies." },
	{ "display.gl_buffer_ring", _config_boolean, "false", "HALO_GL_BUFFER_RING", _environment_value, _platform_desktop,
		"Reuse three OpenGL geometry buffer pairs with 1 to 3 frames in flight on non-Apple desktops. Uses 80 MiB extra and may slow some drivers." },
	{ "display.frames_in_flight", _config_integer, "3", "HALO_FRAMES_IN_FLIGHT", _environment_value,
		_platform_desktop,
		"The most frames the GPU has queued (1 to 8): a frame waits for the GPU\n"
		"to finish the one this many before it, so that frames come evenly when\n"
		"the GPU is the slower; 0 leaves it to the driver." },
	{ "display.show_fps", _config_boolean, "false", "HALO_SHOW_FPS", _environment_set_is_true, _platform_all,
		"Draw the frame rate at the bottom right of a game, counted over half a\n"
		"second: green from 30 frames a second, red below." },
	{ "display.vrr", _config_string, "\"off\"", "HALO_VRR", _environment_value, _platform_desktop,
		"For a variable refresh display (G-SYNC, FreeSync). \"on\" shows the\n"
		"frames with V-Sync and holds them 3 a second under the refresh rate\n"
		"(117 at 120 Hz; display.max_fps where it is lower), so each frame is\n"
		"shown as soon as it is ready, without tearing or V-Sync's lag. \"auto\"\n"
		"turns it on only where the system says VRR is active (gamescope, or a\n"
		"Linux desktop that has it on). \"off\" leaves the frames as they were." },
	{ "display.interpolation", _config_boolean, "true", "HALO_INTERPOLATION", _environment_value, _platform_all,
		"Draw a frame for every display refresh. The game runs 30 ticks a\n"
		"second, and the frames between them are blended. false keeps the\n"
		"game's own 30 frames a second." },
	{ "display.menu_cursor", _config_string, "\"large\"", "HALO_MENU_CURSOR", _environment_value, _platform_desktop,
		"The menus' pointer for the mouse: the game's blue arrow, \"small\",\n"
		"\"medium\", \"large\" or \"extra_large\" (18, 24, 32 or 40 of the menus'\n"
		"480 lines tall, at any resolution), or \"off\" for the system's pointer." },
	{ "display.anti_aliasing", _config_string, DEFAULT_ANTI_ALIASING, "HALO_ANTI_ALIASING", _environment_value,
		_platform_all,
		"bgfx supports FXAA/MSAA; SMAA and SSAA require OpenGL.\n"
		"OpenXR MSAA uses owned eye targets resolved into runtime images;\n"
		"actual headset rendering and GPU cost remain unverified.\n"
		"Smooth jagged edges: \"off\", \"fxaa\", \"smaa\", \"ssaa2x\", \"msaa2x\",\n"
		"\"msaa4x\" or \"msaa8x\". Android has \"off\", \"fxaa\", \"msaa2x\" and\n"
		"\"msaa4x\". The default is \"msaa2x\" on 64-bit computers. It is \"off\"\n"
		"on 32-bit computers and Android." },
	/* Adapted from SutlabSol/OpenCE-Faber d67d7922, AGPL-3.0-or-later.
	 * Stock by default; the existing native render path owns every backend. */
	{ "display.shadow_limit", _config_integer, "0", "HALO_SHADOW_LIMIT", _environment_value, _platform_all,
		"Soft object-shadow budget: 0 keeps the Xbox's unbounded selection.\n"
		"Positive values favor the largest shadows on screen and fade the\n"
		"rest as the crowd moves. A bounded 256-candidate history is used.\n"
		"Changes next native frame; both VR eyes share its decision.\n"
		"Rendering only; actual GPU cost and hardware VR remain unverified." },
	{ "display.shadow_resolution", _config_integer, DEFAULT_SHADOW_RESOLUTION, "HALO_SHADOW_RESOLUTION",
		_environment_value, _platform_all,
		"Shadow size in pixels: 128, 256, 512 or 1024. The Xbox used 128." },
	{ "display.hard_shadow_edges", _config_boolean, "false", "HALO_HARD_SHADOW_EDGES",
		_environment_value, _platform_desktop,
		"Use a single shadow-map texel for crisp projected object shadows. "
		"Off keeps the Classic soft filter." },
	{ "display.anisotropic_filtering", _config_integer, "0", "HALO_ANISOTROPIC_FILTERING", _environment_value,
		_platform_all,
		"Sharper textures seen at an angle: 0, 2, 4, 8 or 16.\n"
		"0 is off, as on the Xbox." },
	{ "display.dxt1_astc", _config_boolean, "true", "HALO_DXT1_ASTC", _environment_value, _platform_android,
		"On a GPU without DXT textures (Mali), give it the DXT1 textures as ASTC,\n"
		"which holds them nearly as they are in a quarter of the memory of the\n"
		"32-bit texels they are otherwise decoded to; false decodes them." },
	{ "display.widescreen", _config_string, "\"dashboard\"", NULL, _environment_value, _platform_xbox,
		"Widescreen on a 16:9 TV. \"dashboard\" follows the Xbox dashboard:\n"
		"with Widescreen set there, the game shows more to the sides and the\n"
		"HUD and menus fit the wide screen. \"off\" keeps the 4:3 picture, as\n"
		"the original game did. Read when Fractum Halo starts." },
	{ "display.frame_rate", _config_integer, "30", NULL, _environment_value, _platform_xbox,
		"Frames a second: 30, as the original game drew, or 60. The game\n"
		"still runs 30 ticks a second. At 60 the view turns every frame and\n"
		"everything else moves as at 30. A busy scene drops to a steady 30\n"
		"until it can hold 60 again. Read when Fractum Halo starts." },
	{ "display.flicker_filter", _config_integer, "5", NULL, _environment_value, _platform_xbox,
		"How much the picture is softened against flicker on an interlaced\n"
		"TV (480i), from 0 to 5. The original game used 5. Lower is sharper\n"
		"and flickers more. The H1 Performance Build uses 1. It does nothing\n"
		"at 480p. Read when Fractum Halo starts." },
#ifdef HALO_CONSOLE_PERFORMANCE_MODE
	{ "display.performance_mode", _config_boolean, "true", "HALO_PERFORMANCE_MODE", _environment_value, _platform_all,
		"Start in performance mode: the level drawn without its decals, dynamic lights, reflections and specular\n"
		"highlights, and no lens flares, for the frame rate. Hold Back and press down on the d-pad (or F9) to switch\n"
		"it in the game." },
	{ "display.performance_lines", _config_integer, "240", "HALO_PERFORMANCE_LINES", _environment_value,
		_platform_all,
		"The lines the picture is drawn with in performance mode, scaled up to the screen: 480 is the game's own,\n"
		"240 a quarter of the pixels." },
	{ "display.performance_view_distance", _config_real, "60.0", "HALO_PERFORMANCE_VIEW_DISTANCE",
		_environment_value, _platform_all,
		"How far performance mode sees, in the game's units (about 3 m): fog thickens to the distance and nothing\n"
		"is drawn beyond it, as the game does with its own thick fog, outside cutscenes. 0 sees as far as the level\n"
		"does." },
	{ "display.performance_model_detail", _config_real, "0.5", "HALO_PERFORMANCE_MODEL_DETAIL", _environment_value,
		_platform_all,
		"What performance mode multiplies a model's size on the screen by when it chooses its detail: smaller goes\n"
		"to coarser geometry sooner and leaves the smallest models out. 1 is the game's own." },
	{ "display.performance_object_transparents", _config_boolean, "false", "HALO_PERFORMANCE_OBJECT_TRANSPARENTS",
		_environment_value, _platform_all,
		"Whether performance mode draws the transparent parts of the level's objects, as glass and glows." },
	{ "display.performance_sky", _config_boolean, "false", "HALO_PERFORMANCE_SKY", _environment_value, _platform_all,
		"Whether performance mode draws the sky, outside cutscenes: without it the fog's color fills in." },
	{ "display.performance_decoration_distance", _config_real, "1.0", "HALO_PERFORMANCE_DECORATION_DISTANCE",
		_environment_value, _platform_all,
		"How far performance mode draws scenery nothing can touch, as plants, in the game's units, outside cutscenes. "
		"0 draws it as far as everything else." },
	{ "display.performance_hud_frames", _config_boolean, "false", "HALO_PERFORMANCE_HUD_FRAMES", _environment_value,
		_platform_all,
		"Whether performance mode draws the HUD's frames and backgrounds, its static pictures." },
#endif
/* (ChupathingyCE's particle and light limits, among the display settings;
0.8.0h's own merge had put the light limits inside debug.gpu_fault_test's
entry, which ChupathingyCE fixed in e3bd5a15) */
	{ "display.duct_tape_logo", _config_boolean, "false", "HALO_DUCT_TAPE_LOGO", _environment_value, _platform_all,
		"Tape over the main menu's logo, in the Chupathingy menus. A certain\n"
		"code on the main menu changes it." },
#ifdef HALO_BROWSER
	/* (the browser build's online play, the page's rooms and the native
	gateway, is wired into the PC screens: Create Game and the Server Browser) */
	{ "display.menus", _config_string, "\"pc\"", "HALO_MENUS", _environment_value, _platform_all,
		"The menus: \"xbox\" for the Xbox's (with Online Games), \"pc\" for the\n"
		"PC version's screens and Server Browser, rebuilt from port/assets/menus\n"
		"(a menus folder here for your own) with this port's fonts and redrawn\n"
		"pictures, not Halo PC's files. Read when the game starts: restart it\n"
		"after a change. Not all of the PC screens are wired yet." },
#else
	{ "display.menus", _config_string, "\"chupathingy\"", "HALO_MENUS", _environment_value, _platform_all,
		"Which menus to use: \"chupathingy\", \"xbox\" or \"gearbox\".\n"
		"Put your own menus in a menus folder next to config.toml.\n"
		"Restart Fractum Halo after a change." },
#endif
	{ "display.menu_language", _config_string, "\"maps\"", "HALO_MENU_LANGUAGE", _environment_value, _platform_all,
		"The PC menus' language: \"maps\" for the language of the Custom Edition\n"
		"whose loc.map is in custom_maps (as that edition shows them; English\n"
		"without one), \"english\" for English. The port's own lines are English." },
	{ "display.map_show_new_game", _config_string, "\"all\"", "HALO_MAP_SHOW_NEW_GAME", _environment_value,
		_platform_all,
		"Which maps New Game's multiplayer list shows: \"all\", \"xbox\", \"ce\",\n"
		"\"md\" or \"mcc\". Show in the list changes it." },
	{ "display.map_sort_new_game", _config_string, "\"default\"", "HALO_MAP_SORT_NEW_GAME", _environment_value,
		_platform_all,
		"The order of New Game's multiplayer list: \"default\", \"az\" or\n"
		"\"recent\" (recently added first). Sort in the list changes it." },
	{ "display.map_show_create_game", _config_string, "\"all\"", "HALO_MAP_SHOW_CREATE_GAME", _environment_value,
		_platform_all,
		"Which maps Create Game's map list shows: \"all\", \"xbox\", \"ce\",\n"
		"\"md\" or \"mcc\". Show in the list changes it." },
	{ "display.map_sort_create_game", _config_string, "\"default\"", "HALO_MAP_SORT_CREATE_GAME",
		_environment_value, _platform_all,
		"The order of Create Game's map list: \"default\", \"az\" or \"recent\"\n"
		"(recently added first). Sort in the list changes it." },
	{ "display.theme", _config_string, "\"blue\"", "HALO_THEME", _environment_value, _platform_all,
		"The colors of the Delta Guide and the setup screen: \"blue\" (Halo\n"
		"Blue), \"green\" (Dashboard Green), \"orange\" (Visor Orange),\n"
		"\"live\" (Live Orange) or \"red\" (Chupathingy Red). A change\n"
		"shows at once." },
	{ "display.high_res_text", _config_boolean, "true", "HALO_HIGH_RES_TEXT", _environment_value, _platform_all,
		"Draw the text and titles of the menus and the HUD with sharp,\n"
		"high-res fonts." },
#ifdef HALO_GUIDE
#define DEFAULT_MENUS_ENGINE "\"overlay\""
#else
#define DEFAULT_MENUS_ENGINE "\"widgets\""
#endif
	{ "display.menus_engine", _config_string, DEFAULT_MENUS_ENGINE, "HALO_MENUS_ENGINE", _environment_value, _platform_all,
		"What draws the Chupathingy menus' Video, Audio and Network Setup and\n"
		"Delta Privacy: \"overlay\" (the Delta Guide's, drawn at the window's\n"
		"resolution) or \"widgets\" (Halo's menu engine, the older pages). A\n"
		"change shows the next time one of them opens." },
	{ "display.lobby", _config_boolean, "true", "HALO_LOBBY", _environment_value, _platform_all,
		"The game lobby of the Chupathingy menus: the players with their\n"
		"teams and READY, the map and the host's menu, for a game you host\n"
		"or joined, for dedicated servers and for split screen. false: the\n"
		"Xbox's System Link and split screen screens, as the Xbox menus have\n"
		"them." },
	{ "display.console_style", _config_string, "\"dropdown\"", "HALO_CONSOLE_STYLE", _environment_value, _platform_all,
		"How the console (the ~ key) looks: \"dropdown\", a panel that slides\n"
		"down from the top with its scrollback (PgUp, PgDn, the wheel), or\n"
		"\"classic\", the Xbox's lines at the bottom of the screen." },
	{ "display.console_height", _config_real, "0.45", "HALO_CONSOLE_HEIGHT", _environment_value, _platform_all,
		"How much of the screen the drop-down console covers, 0.2 to 0.9." },
	{ "display.developer_flames", _config_boolean, "true", "HALO_DEVELOPER_FLAMES", _environment_value, _platform_all,
		"In Delta games, a flame on the helmets of verified Chupathingy testers\n"
		"(blue), developers (red) and the project lead (white). Looks only." },
	{ "display.camo_weapon_fix", _config_boolean, "false", "HALO_CAMO_WEAPON_FIX", _environment_value,
		_platform_all,
		"true: your camouflaged first-person weapon is drawn in front of walls.\n"
		"false (the default): walls close by cut it away, as on the Xbox.\n"
		"Drawing only. Based on work by goatbutt and the OpenH1 team." },
	{ "display.title_font", _config_string, "\"classic\"", "HALO_TITLE_FONT", _environment_value, _platform_all,
		"The font of the menus' titles. \"classic\" looks like Halo's own titles.\n"
		"\"cyborg\" uses the same font as the menu text. \"halo\" draws the\n"
		"screens' titles in Halo's own lettering, made from your own ui.map\n"
		"(nothing is saved or shared). A change shows at once.\n"
		"The consoles have \"classic\" only." },
	{ "display.high_res_hud", _config_boolean, "true", "HALO_HIGH_RES_HUD", _environment_value, _platform_all,
		"Draw the HUD from the high-res assets." },
	{ "display.hud_button_style", _config_string, "\"classic\"", "HALO_HUD_BUTTON_STYLE", _environment_value, _platform_all,
		"Manual high-res gameplay button style, preserved while automatic detection\n"
		"is on. Xbox: classic, gems, menu_gems (dark gems), xbox_modern.\n"
		"PlayStation: ps_classic, ps_gems, ps_dark_gems, ps_modern.\n"
		"Switch: switch_classic, switch_gems, switch_modern. Controllers require high_res_hud.\n"
		"keyboard selects binding-aware gameplay keycaps independently of high_res_hud." },
	{ "display.menu_button_glyphs", _config_boolean, "false", "HALO_MENU_BUTTON_GLYPHS", _environment_value, _platform_all,
		"Use the selected keyboard/controller style in PC-menu face-button legends." },
	{ "display.keyboard_glyphs", _config_boolean, "false", "HALO_KEYBOARD_GLYPHS", _environment_value, _platform_all,
		"With auto button detection on, show binding-aware gameplay keycaps after\n"
		"keyboard/mouse activity. Off preserves existing prompts. Manual keyboard\n"
		"style works with detection off. Menu legends require menu_button_glyphs." },
	{ "display.hud_bumper_style", _config_string, "\"original\"", "HALO_HUD_BUMPER_STYLE", _environment_value, _platform_all,
		"Xbox Classic, Gems and Dark Gems bumpers: original (black/white) or modern\n"
		"(LB/RB). Shared by local players, including automatic button detection.\n"
		"Requires high_res_hud; other button styles keep their own artwork." },
	{ "display.hud_button_style_xbox", _config_string, "\"classic\"", "HALO_HUD_BUTTON_STYLE_XBOX", _environment_value, _platform_all,
		"Remembered automatic Xbox style: classic, gems, menu_gems, xbox_modern." },
	{ "display.hud_button_style_ps", _config_string, "\"ps_classic\"", "HALO_HUD_BUTTON_STYLE_PS", _environment_value, _platform_all,
		"Remembered automatic PlayStation style: ps_classic, ps_gems, ps_dark_gems, ps_modern." },
	{ "display.hud_button_style_switch", _config_string, "\"switch_classic\"", "HALO_HUD_BUTTON_STYLE_SWITCH", _environment_value, _platform_all,
		"Remembered automatic Switch style: switch_classic, switch_gems, switch_modern." },
	{ "display.widescreen_loading", _config_boolean, "true", "HALO_WIDESCREEN_LOADING", _environment_value, _platform_all,
		"Widen the stock loading screen, keeping its original picture, sweep\n"
		"and glow trails. False keeps the central 4:3 framing." },
#ifndef HALO_CONSOLE_NO_TEXT_FIELDS
	{ "display.high_res_text_fields", _config_boolean, "false", "HALO_HIGH_RES_TEXT_FIELDS", _environment_value,
		_platform_all,
		"With display.high_res_text: draw each letter from a distance field,\n"
		"sharp at any size and any resolution. false draws the letters as\n"
		"pictures made for the window's size, as before." },
#endif
	{ "display.high_res_font", _config_string, "\"\"", "HALO_HIGH_RES_FONT", _environment_value, _platform_all,
		"A font file (.ttf or .otf) for the high-res text and Online Games.\n"
		"A name alone means a file in data/fonts next to the maps folder.\n"
		"Leave it empty for the built-in fonts." },
	{ "display.high_res_font_large", _config_string, "\"\"", "HALO_HIGH_RES_FONT_LARGE", _environment_value,
		_platform_all,
		"A font file for the large text only. It works like\n"
		"display.high_res_font. Leave it empty to use that one." },
	{ "display.skip_intro", _config_boolean, "false", "HALO_SKIP_INTRO", _environment_set_is_true, _platform_all,
		"Skip the intro movie and go straight to the main menu." },
	{ "display.player_names", _config_string, "\"none\"", "HALO_PLAYER_NAMES", _environment_value, _platform_all,
		"In multiplayer, whose names show above their heads: \"all\",\n"
		"\"allies\", \"enemies\" or \"none\". Only where the host allows it\n"
		"(network.allow_player_names); elsewhere a name shows only on the player\n"
		"you aim at, as on the Xbox." },
	{ "display.player_name_scale", _config_real, "1.0", "HALO_PLAYER_NAME_SCALE", _environment_value, _platform_all,
		"The size of player names, from 0.25 to 4." },
#ifdef HALO_PORT_VOICE_AUDIO
	{ "display.voice_speakers", _config_boolean, "true", "HALO_VOICE_SPEAKERS", _environment_value, _platform_all,
		"Show who is talking in voice chat, small, at the top right." },
#endif
	{ "display.text_chat", _config_boolean, "true", "HALO_TEXT_CHAT", _environment_value, _platform_all,
		"Show the text chat of network games: false hides its lines and keeps\n"
		"its keys (and a controller's D-pad Up) from opening it, as for purists\n"
		"and streamers." },
	{ "display.chat_style", _config_string, "\"colors\"", "HALO_CHAT_STYLE", _environment_value, _platform_all,
		"With \"colors\", OpenCE chat uses team colors and the scoreboard shows name colors.\n"
		"With \"white\", chat is white and the scoreboard uses plain names." },
	{ "display.match_timer", _config_string, "\"off\"", "HALO_MATCH_TIMER", _environment_value, _platform_all | _platform_xbox,
		"A multiplayer game's clock on screen: \"off\", \"remaining\" (the time\n"
		"left, or the time played in a game with no time limit) or \"elapsed\"\n"
		"(the time played). An older true is \"remaining\", false is \"off\"." },
	{ "display.match_timer_position", _config_string, "\"top\"", "HALO_MATCH_TIMER_POSITION", _environment_value,
		_platform_all | _platform_xbox,
		"Where display.match_timer draws the clock: \"top\" (centered at the top\n"
		"of the view) or \"bottom_right\" (the view's bottom right corner)." },
	{ "display.passenger_third_person", _config_boolean, "false", "HALO_PASSENGER_THIRD_PERSON", _environment_value, _platform_all,
		"Third-person Warthog and Scorpion passengers. Weapon zoom is disabled." },
	{ "display.on_foot_third_person", _config_boolean, "false", "HALO_ON_FOOT_THIRD_PERSON", _environment_value, _platform_all,
		"Follow your own character on foot in any game mode.\n"
		"Weapon zoom uses first person. Vehicle and cinematic cameras keep their usual behavior." },
	{ "display.third_person_distance", _config_real, "2.1", "HALO_THIRD_PERSON_DISTANCE", _environment_value, _platform_all,
		"Distance of the optional third-person camera." },
	{ "display.third_person_horizontal", _config_real, "0.45", "HALO_THIRD_PERSON_HORIZONTAL", _environment_value, _platform_all,
		"Negative moves the camera left. Positive moves it right." },
	{ "display.third_person_vertical", _config_real, "0.25", "HALO_THIRD_PERSON_VERTICAL", _environment_value, _platform_all,
		"Negative moves the camera down. Positive moves it up." },
	{ "display.powerup_timers", _config_boolean, "false", "HALO_POWERUP_TIMERS", _environment_value, _platform_all | _platform_xbox,
		"Show the seconds left on your active camouflage, overshield and\n"
		"full spectrum vision." },
#if defined(HALO_GAME_BROWSER) || defined(HALO_CONSOLE_GAME_REPORTS)
	{ "display.medals", _config_boolean, "false", "HALO_MEDALS", _environment_value, _platform_all | _platform_xbox,
		"Show your medals on the HUD as you earn them in multiplayer (Double\n"
		"Kill, Killing Spree): their icons in a row on the left, or their\n"
		"names on a build without the icons. Off by default, as Halo shows\n"
		"none. Your medals are counted in your service record either way." },
#endif
	{ "display.follow_camera", _config_string, "\"off\"", "HALO_FOLLOW_CAMERA", _environment_value,
		_platform_all | _platform_xbox,
		"After you die, watch a living player's view, where the host allows it\n"
		"(network.allow_follow_camera). \"long_waits\" does it only during a\n"
		"long respawn wait, \"always\" every time, and \"off\" never, as on the\n"
		"Xbox. LB and RB, or Q and E, switch players." },
	{ "display.follow_camera_after", _config_real, "5.0", "HALO_FOLLOW_CAMERA_AFTER", _environment_value,
		_platform_all | _platform_xbox,
		"For \"long_waits\": a respawn wait longer than this many seconds is a\n"
		"long one. It counts from when the death camera is done." },
	{ "display.death_camera", _config_string, "\"xbox\"", "HALO_DEATH_CAMERA", _environment_value,
		_platform_all,
		"Multiplayer death view. Use xbox to cycle after 15 seconds, or body to stay on your body.\n"
		"Follow Camera takes priority. coop_eyes watches an on-foot co-op ally in first person." },
	{ "display.simple_colors", _config_boolean, "false", "HALO_SIMPLE_COLORS", _environment_value,
		_platform_all,
		"Show other players in red in free-for-all matches. Team colors stay unchanged." },
	{ "display.auto_scoreboard", _config_string, "\"off\"", "HALO_AUTO_SCOREBOARD", _environment_value,
		_platform_all,
		"Show multiplayer scores automatically. Choose off, dead (while awaiting respawn), or always." },
	/* OpenCE #958 (Guven, 49992f87ce and 1728f5048b). Keep the player's
	   preference separate from the host's permission. */
	{ "display.kill_feed", _config_boolean, "false", "HALO_KILL_FEED", _environment_value, _platform_all,
		"Show other players' kills and deaths in multiplayer HUD messages when\n"
		"the host allows it. Off shows only your own kills and deaths." },
	{ "display.scoreboard_team_layout", _config_string, "\"teams\"", "HALO_SCOREBOARD_TEAM_LAYOUT", _environment_value,
		_platform_all | _platform_xbox,
		"A team game's scoreboard. \"teams\" gives each team a column.\n"
		"\"score\" lists everyone in order of score." },
	{ "display.scoreboard_stats", _config_boolean, "false", "HALO_SCOREBOARD_STATS", _environment_value,
		_platform_all,
		"Show kills and deaths on the full scoreboard. Campaign co-op counts hostile kills." },
	{ "display.scoreboard_background", _config_boolean, "true", "HALO_SCOREBOARD_BACKGROUND", _environment_value,
		_platform_all | _platform_xbox,
		"Draw a panel behind the multiplayer scoreboard." },
	{ "display.scoreboard_background_color", _config_string, "\"16, 16, 16, 150\"", "HALO_SCOREBOARD_BACKGROUND_COLOR",
		_environment_value, _platform_all | _platform_xbox,
		"The scoreboard panel's color, as \"red, green, blue, alpha\".\n"
		"Each is 0 to 255." },
	{ "display.scoreboard_icons", _config_boolean, "true", "HALO_SCOREBOARD_ICONS", _environment_value,
		_platform_all | _platform_xbox,
		"Show the scoreboard's icons: platform logos and the Delta mark of\n"
		"verified players. false shows just names and scores." },
	{ "display.scoreboard_platforms", _config_string, "\"auto\"", "HALO_SCOREBOARD_PLATFORMS", _environment_value,
		_platform_all,
		"Show each Chupathingy player's platform logo on the scoreboard.\n"
		"\"auto\" shows them only with the Chupathingy menus. \"on\" always\n"
		"shows them, and \"off\" never does." },
	{ "display.show_quit_players", _config_boolean, "true", "HALO_SHOW_QUIT_PLAYERS", _environment_value,
		_platform_all | _platform_xbox,
		"Keep players who quit on the multiplayer scoreboard." },
	{ "display.join_screen", _config_boolean, "true", "HALO_JOIN_SCREEN", _environment_value, _platform_all,
		"Show the loading screen while a game is joined or its map downloads,\n"
		"with what is going on and B to cancel. false: a small panel over the\n"
		"game list." },
	{ "debug.join_screen", _config_string, "\"\"", "HALO_JOIN_SCREEN_PREVIEW", _environment_value, _platform_desktop,
		"The join screen (display.join_screen) over the main menu once, with\n"
		"nothing joined, for tests and screenshots: \"connecting\",\n"
		"\"downloading\" or \"password\" (a locked game's password box), then\n"
		"\":<game name>\" if you like. Leave it empty for none." },
	{ "display.loading_screen", _config_boolean, "true", "HALO_LOADING_SCREEN", _environment_value,
		_platform_all,
		"Hold the loading screen up for a while when a level loads, the way\n"
		"the Xbox's disc did. The next two settings say how long. false loads\n"
		"every level as fast as it can." },
	{ "display.loading_screen_campaign_seconds", _config_real, "0.75", "HALO_LOADING_SCREEN_CAMPAIGN_SECONDS",
		_environment_value, _platform_all,
		"The shortest time the loading screen stays up for a campaign level\n"
		"on this machine, in seconds, up to 30. Split screen co-op counts.\n"
		"0 means no wait. A longer load shows for as long as it takes." },
	{ "display.loading_screen_multiplayer_seconds", _config_real, "0.75", "HALO_LOADING_SCREEN_MULTIPLAYER_SECONDS",
		_environment_value, _platform_all,
		"The same for every other game, up to 5: split screen multiplayer,\n"
		"system link, online and network co-op. The network waits while the\n"
		"loading screen is up." },
#ifdef HALO_SHADER_PREP
	{ "display.prepare_shaders", _config_boolean, "true", "HALO_PREPARE_SHADERS", _environment_value, _platform_all,
		"Prepare known shaders while the level loads to reduce hitches. This\n"
		"can add up to 5 seconds to loading. Supported Vulkan configurations\n"
		"also prepare known pipelines. Further draws can add to the local\n"
		"list for later visits. Set false to create shaders on first use.\n"
		"Restart to apply." },
#endif
#ifndef HALO_CONSOLE_NO_LOADING_PICTURE
	{ "display.xbox_loading_picture", _config_boolean, "true", "HALO_XBOX_LOADING_PICTURE", _environment_value,
		_platform_all,
		"true: the loading screen shows the Xbox's own picture, xbox_loading.tga\n"
		"in your maps folder (a PAL disc's loading.tga works too), and Fractum Halo's\n"
		"when there is none (a manual install without the disc's file). false:\n"
		"always Fractum Halo's." },
#endif
	{ "display.pause_change_teams", _config_boolean, "true", "HALO_PAUSE_CHANGE_TEAMS", _environment_value,
		_platform_all,
		"Show CHANGE TEAMS in the pause menu of a team game." },
#ifndef HALO_CONSOLE_NO_CONTROLS
	{ "display.pause_controls", _config_boolean, "true", "HALO_PAUSE_CONTROLS", _environment_value, _platform_all,
		"Show CONTROLS in the pause menu." },
#endif
	{ "display.delta_profile", _config_boolean, "true", "HALO_DELTA_PROFILE", _environment_value, _platform_all,
		"Show Delta Profile in the menus and Online Games." },
#ifdef HALO_GAME_BROWSER
	{ "display.online_games_view", _config_string, "\"public\"", "HALO_ONLINE_GAMES_VIEW", _environment_value,
		_platform_all,
		"The list Online Games opens on (LB and RB switch): \"all\",\n"
		"\"public\" (Chupathingy and players' public games, no OpenCE\n"
		"dedicated servers), \"chupathingy\" or \"opence\" (OpenCE's\n"
		"dedicated servers)."
#ifdef _WIN64
		" Use \"pinned\" for your saved online hosts."
#endif
	},
	{ "display.opence_empty_servers", _config_string, "\"folded\"", "HALO_OPENCE_EMPTY_SERVERS", _environment_value,
		_platform_all,
		"Empty OpenCE dedicated servers in Online Games' ALL and OPENCE lists:\n"
		"\"folded\" puts them in one row at the end (A opens it), \"shown\"\n"
		"lists each one." },
#endif
	{ "display.profile_names", _config_boolean, "true", "HALO_PROFILE_NAMES", _environment_value, _platform_all,
		"In Delta games, show players by their shared Delta profile name." },
	{ "display.verified_mark", _config_boolean, "true", "HALO_VERIFIED_MARK", _environment_value, _platform_all,
		"In Delta games, show a small Delta mark on the scoreboard, beside the\n"
		"names of players whose Delta profile is proven. Other players' names\n"
		"never start with @ or a Delta then." },
	{ "display.server_messages", _config_boolean, "true", "HALO_SERVER_MESSAGES", _environment_value, _platform_all | _platform_xbox,
		"Show the banner for a Delta server's warnings and notices." },
	{ "display.server_message_text_color", _config_string, "\"\"", "HALO_SERVER_MESSAGE_TEXT_COLOR",
		_environment_value, _platform_all,
		"The banner's text color, as \"#RRGGBB\" or \"#RRGGBBAA\".\n"
		"Leave it empty for the default." },
	{ "display.server_message_border_color", _config_string, "\"\"", "HALO_SERVER_MESSAGE_BORDER_COLOR",
		_environment_value, _platform_all,
		"The banner's outline color, as \"#RRGGBB\" or \"#RRGGBBAA\".\n"
		"Leave it empty for the default." },
	{ "display.server_message_background_color", _config_string, "\"\"", "HALO_SERVER_MESSAGE_BACKGROUND_COLOR",
		_environment_value, _platform_all,
		"The banner's background color, as \"#RRGGBB\" or \"#RRGGBBAA\".\n"
		"Leave it empty for the default." },
	{ "display.latency_meter", _config_boolean, "false", "HALO_LATENCY_METER", _environment_value, _platform_all,
		"In a network game, your round trip to the host in milliseconds at the\n"
		"screen's top right, with bars (the host: its slowest player's), and\n"
		"\"Connection problem\" when the host has sent nothing for two seconds;\n"
		"the scoreboard's pings in the same colours, as this machine times them." },
	{ "display.shader_cache", _config_boolean, "true", "HALO_SHADER_CACHE", _environment_value, _platform_desktop,
		"Keep the GPU programs the game links under the save root (shader_cache),\n"
		"and load them from there next time instead of linking them again, which\n"
		"stalls a frame on some drivers; false links each every run." },
#if HALO_MCC
	{ "display.mcc_texture_prepare_mb", _config_integer, "0", "HALO_MCC_TEXTURE_PREPARE_MB", _environment_value, _platform_desktop,
		"MCC only: prepare large non-paletted textures during loading, within\n"
		"this estimated GPU memory budget in MiB (0 disables, maximum 512).\n"
		"Does not change texture quality or the Xbox/Custom Edition caches." },
#endif
	{ "display.stats_log", _config_boolean, "false", "HALO_STATS_LOG", _environment_value, _platform_all,
		"A line a second in the log with the frame rate, the mode, the map, the\n"
		"renderer and the size of the 3D view, so a graphics bug's report or two\n"
		"builds compared say which of them was running and at what frame rate.\n"
		"Nothing is sent anywhere; off by default." },
	{ "display.version_watermark", _config_boolean, "false", "HALO_VERSION_WATERMARK", _environment_value,
		_platform_all | _platform_xbox,
		"Show the build's version in the bottom right corner while playing." },
	{ "display.direct_camera", _config_boolean, "true", "HALO_DIRECT_CAMERA", _environment_value, _platform_all | _platform_xbox,
		"In first person, turn the view in the same frame that the mouse,\n"
		"a stick or touch moves it." },
	{ "display.fov", _config_real, "0.0", "HALO_FOV", _environment_value, _platform_all,
		"The first-person view's field of view on foot, in degrees across at\n"
		"16:9 (20 to 150); 0 keeps the stock view. Vehicles, cinematics and\n"
		"scripted cameras keep their own." },
	{ "display.reticle_scales_with_fov", _config_boolean, "true", "HALO_RETICLE_SCALES_WITH_FOV", _environment_value, _platform_all,
		"Scale the crosshair with field of view. Off keeps its stock size. VR uses its own reticle size." },
	{ "display.viewmodel_fov", _config_real, "0.0", "HALO_VIEWMODEL_FOV", _environment_value, _platform_all,
		"The first-person weapon's and hands' field of view, in degrees across\n"
		"at 16:9 (20 to 150); 0 keeps the weapon's stock view, also when\n"
		"display.fov widens the world." },
	{ "display.viewmodel_visible", _config_boolean, "true", "HALO_VIEWMODEL_VISIBLE", _environment_value, _platform_all,
		"Draw the first-person weapon, hands and what is attached to them.\n"
		"Off, they are not drawn; firing, animation, sound and lights go on." },
	{ "display.viewmodel_shield", _config_boolean, "false", "HALO_VIEWMODEL_SHIELD", _environment_value, _platform_all,
		"The energy shield's flare on the first-person arms too, as on the body\n"
		"(the stock game draws it on the body only)." },
	{ "display.infection_forms", _config_string, "\"classic\"", "HALO_INFECTION_FORMS", _environment_value, _platform_all,
		"Local Infection appearance using combat forms included in the map. Applies next match." },
	{ "display.first_person_legs", _config_boolean, "false", "HALO_FIRST_PERSON_LEGS", _environment_value, _platform_all,
		"Your own legs in first person, seen looking down: your body as others\n"
		"see it, drawn from the waist down, moving as it moves." },
	{ "display.shield_glow", _config_boolean, "false", "HALO_SHIELD_GLOW", _environment_value, _platform_all,
		"Energy shields light what is around them as they flare, as plasma\n"
		"does, in the shield's own color. In a network game, the host's\n"
		"network.shield_effects decides, unless it is \"players\" (each\n"
		"player's own) or the game is co-op." },
	{ "display.shield_glow_intensity", _config_string, "\"default\"", "HALO_SHIELD_GLOW_INTENSITY", _environment_value, _platform_all,
		"How far the shield glow reaches: \"default\" or \"light_show\" (three\n"
		"times as far, and at full strength from a third of the flare).\n"
		"In a network game, the host's network.shield_effects decides, unless\n"
		"it is \"players\" (each player's own) or the game is co-op." },
	{ "display.armor_finish", _config_string, "\"classic\"", "HALO_ARMOR_FINISH", _environment_value, _platform_desktop,
		"Local unlockable armor finish: classic, scout, recon or commando. Unavailable choices use classic." },
	{ "display.armor_helmet", _config_string, "\"classic\"", "HALO_ARMOR_HELMET", _environment_value, _platform_desktop,
		"Local unlockable armor helmet: classic, scout, recon or commando. Unavailable choices use classic." },
	{ "display.armor_shoulders", _config_string, "\"classic\"", "HALO_ARMOR_SHOULDERS", _environment_value, _platform_desktop,
		"Local unlockable armor shoulders: classic, scout, recon or commando. Unavailable choices use classic." },
	{ "display.armor_chest", _config_string, "\"classic\"", "HALO_ARMOR_CHEST", _environment_value, _platform_desktop,
		"Local unlockable armor chest: classic, scout, recon or commando. Unavailable choices use classic." },
	/* OpenCE 49de08666c (chestahh). Shield color and glow remain independent. */
	{ "display.shield_look", _config_string, "\"classic\"", "HALO_SHIELD_LOOK", _environment_value, _platform_all,
		"\"classic\" keeps the map's shields. \"classic_with_sprinkles\" (Enhanced)\n"
		"adds arcs and a recharge flare to stock player shields. Multiplayer\n"
		"requires network.allow_shield_look except in co-op." },
	{ "display.shield_color", _config_string, "\"default\"", "HALO_SHIELD_COLOR", _environment_value, _platform_all,
		"Your energy shield's color, as this machine draws it: \"default\" (the\n"
		"shield's own) or a multiplayer armor color: white, black, red, blue,\n"
		"gray, yellow, green, pink, purple, cyan, cobalt, orange, teal, sage,\n"
		"brown, tan, maroon or salmon." },
	{ "display.overshield_effect", _config_boolean, "false", "HALO_OVERSHIELD_EFFECT", _environment_value, _platform_all,
		"The overshield as this machine draws it: its flare rising up the body as\n"
		"it charges (2 seconds, 3 from a shield that was down) and staying lit,\n"
		"its energy slower, in its own color (the powerup's), on the first-person\n"
		"arms too with viewmodel_shield; a hit on it plays what the projectile\n"
		"plays on an Elite's shield. Only what is drawn and heard changes.\n"
		"In a network game, the host's network.shield_effects decides, unless\n"
		"it is \"players\" (each player's own) or the game is co-op." },

	{ "display.far_clip_distance", _config_real, "1024.0", "HALO_FAR_CLIP_DISTANCE", _environment_value, _platform_all,
		"How far the world is drawn, up to 10000. The Xbox used 1024." },
	{ "display.full_model_detail", _config_boolean, "false", "HALO_FULL_MODEL_DETAIL", _environment_value,
		_platform_all,
		"Draw every model at full detail at any distance." },
	{ "display.ray_tracing", _config_string, "\"off\"", "HALO_RAY_TRACING", _environment_value,
		_platform_desktop,
		"Ray-traced lighting (the OpenGL renderer, 64-bit Linux, a GPU with\n"
		"VK_KHR_ray_query: Vulkan beside OpenGL), traced against the level's\n"
		"and the objects' render geometry. \"off\" (the default) draws as the\n"
		"Xbox does. \"shadows\": the sun's shadows of characters, vehicles and\n"
		"props, in place of their projected ones. \"ao\": and ambient occlusion\n"
		"and reflections. Set here only until bgfx draws it (the menus have no\n"
		"row for it). Live, drawing only." },
	{ "display.ray_tracing_quality", _config_string, "\"auto\"", "HALO_RAY_TRACING_QUALITY", _environment_value,
		_platform_desktop,
		"What display.ray_tracing costs. \"high\": every pixel traced, four\n"
		"rays toward the sun and four of occlusion. \"medium\": one pixel of\n"
		"each 2x2 block a frame at 1280x800 (a different one each frame,\n"
		"brought up to full size by depth), two and two; the blocks wider in a\n"
		"larger view (3x3 at 1920x1080), so that the cost does not grow with\n"
		"the pixels. \"low\": one of each 3x3 block (4x4 at 1920x1080), one\n"
		"and one. \"auto\" (the default): medium on an integrated GPU (an\n"
		"APU), high on others. Live, drawing only." },
	{ "display.glow", _config_string, "\"off\"", "HALO_GLOW", _environment_value, _platform_all,
		"A bloom (OpenGL and bgfx). \"off\" (the default) draws as the Xbox\n"
		"does. \"on\": the lights, the self-lit surfaces, plasma and muzzle\n"
		"flashes glow, seven levels wide (past white with display.hdr, from\n"
		"display.glow_threshold without it). Live, drawing only. \"shafts\",\n"
		"retired in v0.9.3, added the sky's light streaked toward the sun\n"
		"(OpenGL): a file that has it is asked once about \"on\" where it\n"
		"drew them." },
	{ "display.glow_intensity", _config_real, "0.45", "HALO_GLOW_INTENSITY", _environment_value, _platform_all,
		"display.glow's strength, 0 to 4 (0.45, the default: subtle). Set here\n"
		"only; display.lighting's \"max\" turns the glow on." },
	{ "display.glow_threshold", _config_real, "0.6", "HALO_GLOW_THRESHOLD", _environment_value, _platform_all,
		"The brightness (linear, 1 is white) display.glow starts from." },
	{ "display.lighting_unit_floor", _config_real, "0.8", "HALO_LIGHTING_UNIT_FLOOR", _environment_value,
		_platform_desktop,
		"In a network game, the darkest display.ray_tracing may make a player,\n"
		"a vehicle or a projectile (0.5 to 1.0): the online brightness floor,\n"
		"so that nobody hides in a shadow only some machines draw." },
	{ "display.lighting", _config_string, "\"enhanced\"", "HALO_LIGHTING", _environment_value, _platform_all,
		"Lighting for native levels. Xbox uses classic light effects, Enhanced uses\n"
		"the default settings and Max enables per-pixel lighting and Halo 2 shadows.\n"
		"Individually configured lighting settings take precedence." },
	{ "display.per_pixel_lighting", _config_boolean, "false", "HALO_PER_PIXEL_LIGHTING", _environment_value,
		_platform_all,
		"Light models for each pixel instead of each vertex, on OpenGL or bgfx.\n"
		"A pending or failed bgfx enhanced shader keeps vertex lighting." },
	{ "display.structure_culling", _config_integer, "31", "HALO_STRUCTURE_CULLING", _environment_value,
		_platform_all,
		"Which tests skip the level's triangles the camera cannot see, as bits\n"
		"added together: 1 outside the view, 2 groups facing away, 4 triangles\n"
		"facing away, 8 smaller groups, 16 nearer rooms first; 0 walks them as\n"
		"the Xbox does. The console's structure_culling changes it until the\n"
		"game quits." },
	{ "display.model_detail", _config_string, "\"stock\"", "HALO_MODEL_DETAIL", _environment_value, _platform_all,
		"Which of their levels of detail models are drawn at: \"stock\" chooses by\n"
		"their size on the Xbox's 480 lines, at any resolution; \"native\" by their\n"
		"size on the display's, so that more detail is kept at a distance at high\n"
		"resolutions; \"highest\" draws the models \"native\" does, each at its most\n"
		"detailed level." },
	{ "display.reversed_depth", _config_boolean, "true", "HALO_REVERSED_DEPTH", _environment_value, _platform_desktop,
		"Keep depth in 32-bit floats, reversed (1 near, 0 far), as precise far\n"
		"away as near: surfaces a few millimetres apart (the lights on Blood\n"
		"Gulch's base) stay apart at any distance in place of flickering\n"
		"through each other. false: 24 bits, as the Xbox's. Taken up when the\n"
		"game starts." },
	{ "display.gamma", _config_real, "1.0", "HALO_GAMMA", _environment_value, _platform_desktop,
		"Brightness of the desktop picture and HUD. 1.0 keeps the original\n"
		"picture. Raise it to lift shadows or lower it to deepen them.\n"
		"Range 0.5 to 2.0. The setting takes effect without restarting." },
	{ "display.dithering", _config_boolean, "false", "HALO_DITHERING", _environment_value, _platform_desktop,
		"OpenGL fixed-point windows only. Smooth color bands in fog and skies with fine, stationary grain.\n"
		"Uses twice the normal SDR color buffer memory." },
	{ "display.hdr", _config_boolean, "false", "HALO_HDR", _environment_value, _platform_all,
		"OpenGL only; bgfx currently renders SDR.\n"
		"Draw the 3D view into a floating-point back buffer, which keeps what\n"
		"the game's additive effects (explosions, plasma, lights, the sun's\n"
		"glare) add past white, and tone map it before the HUD is drawn:\n"
		"display.hdr_tone_mapping brings it back to the display's range\n"
		"instead of clipping it. false draws into 8 bits a channel, as the\n"
		"Xbox does." },
	{ "display.hdr_exposure", _config_real, "1.0", "HALO_HDR_EXPOSURE", _environment_value, _platform_all,
		"With display.hdr, the 3D view's brightness in linear light before it\n"
		"is tone mapped, 0.25 to 4.0." },
	{ "display.hdr_tone_mapping", _config_string, "\"gt7\"", "HALO_HDR_TONE_MAPPING", _environment_value,
		_platform_all,
		"With display.hdr, the curve that fits the brightest light into what the\n"
		"display shows: \"gt7\" (Gran Turismo 7's: the brightest light turns to\n"
		"white, as film shows it), \"neutral\" (the picture as drawn, its\n"
		"brightest parts rolled off at their own colour), \"aces\" (filmic,\n"
		"more contrast) or \"reinhard\" (softer, and darker throughout)." },
	{ "display.hdr_output", _config_boolean, "false", "HALO_HDR_OUTPUT", _environment_value, _platform_desktop,
		"With display.hdr, ask for a floating-point window (scRGB), so that an\n"
		"HDR display shows what is past white brighter than the desktop's\n"
		"white rather than tone mapped down to it; the operating system's HDR\n"
		"must be on. Taken up when the game starts." },
	{ "display.hdr_paper_white", _config_integer, "0", "HALO_HDR_PAPER_WHITE", _environment_value, _platform_desktop,
		"With display.hdr_output on an HDR display, how bright white is, in\n"
		"nits (80 to 1000): the HUD, the menus, and the 3D view's white. 0:\n"
		"Windows' SDR content brightness." },
	{ "display.hdr_peak_brightness", _config_integer, "0", "HALO_HDR_PEAK_BRIGHTNESS", _environment_value,
		_platform_desktop,
		"With display.hdr_output on an HDR display, the brightest the display\n"
		"shows, in nits (250 to 10000), which the brightest light is fitted to.\n"
		"0: what Windows reports (set by its HDR Calibration app)." },

	{ "display.light_effects", _config_string, "\"auto\"", "HALO_LIGHT_EFFECTS", _environment_value,
		_platform_desktop,
		"Native Light effects on OpenGL or bgfx. bgfx model effects remain\n"
		"unverified on actual GPUs and fall back when resources are unavailable.\n"
		"Light from projectiles, muzzle flashes, glowing emitters and held\n"
		"weapons, with soft falloff, and blocked by walls. \"high\" is all of\n"
		"it, \"low\" only the shots and muzzle flashes, \"off\" the game's own\n"
		"lighting, as on the Xbox. \"auto\" is \"high\", or \"off\" on a software\n"
		"renderer. \"custom\" uses the individual light-effect switches.\n"
		"Players receive the original light from shots in range and 35% of\n"
		"added glows. Based on chester's dynamic lighting in GulchCE." },
	{ "display.world_tracing", _config_string, "\"off\"", "HALO_WORLD_TRACING", _environment_value,
		_platform_windows,
		"Preview world rendering on Windows x64 Vulkan with OpenRemix. "
		"Off keeps raster lighting; ray traces direct lighting; path adds indirect bounces." },
	{ "display.tracing_upscaling", _config_string, "\"off\"", "HALO_TRACING_UPSCALING", _environment_value,
		_platform_windows,
		"FSR 3.1 quality, balanced or performance for world tracing. Off uses native resolution." },
	/* GulchCE's individual effect names, consumed by the existing shared
	 * lighting_config table only with display.light_effects = "custom".
	 * Auto/Low/High/Off retain their existing meanings and defaults. */
	{ "display.plasma_lighting", _config_boolean, "false", "HALO_PLASMA_LIGHTING", _environment_value, _platform_desktop,
		"Custom Light effects: soft projectile-flight illumination." },
	{ "display.muzzle_lighting", _config_boolean, "false", "HALO_MUZZLE_LIGHTING", _environment_value, _platform_desktop,
		"Custom Light effects: soft, fading muzzle illumination." },
	{ "display.plasma_occlusion", _config_boolean, "false", "HALO_PLASMA_OCCLUSION", _environment_value, _platform_desktop,
		"Custom Light effects: collision-filter enhanced lights.\n"
		"This is light visibility, not ambient occlusion or ray tracing." },
	{ "display.ammo_counter_lighting", _config_boolean, "false", "HALO_AMMO_COUNTER_LIGHTING", _environment_value, _platform_desktop,
		"Custom Light effects: held Assault Rifle counter illumination." },
	{ "display.needler_lighting", _config_boolean, "false", "HALO_NEEDLER_LIGHTING", _environment_value, _platform_desktop,
		"Custom Light effects: held Needler crystal illumination." },
	{ "display.jackal_shield_lighting", _config_boolean, "false", "HALO_JACKAL_SHIELD_LIGHTING", _environment_value, _platform_desktop,
		"Custom Light effects: visible Jackal shield illumination." },
	{ "display.covenant_shield_lighting", _config_boolean, "false", "HALO_COVENANT_SHIELD_LIGHTING", _environment_value, _platform_desktop,
		"Custom Light effects: stationary Covenant shield illumination." },
	{ "display.fuel_rod_lighting", _config_boolean, "false", "HALO_FUEL_ROD_LIGHTING", _environment_value, _platform_desktop,
		"Custom Light effects: exposed Grunt/Hunter fuel-rod illumination." },
	{ "display.weapon_glow", _config_boolean, "false", "HALO_WEAPON_GLOW", _environment_value, _platform_desktop,
		"Custom Light effects: held energy-weapon illumination." },
	{ "display.plasma_prong_lighting", _config_boolean, "false", "HALO_PLASMA_PRONG_LIGHTING", _environment_value, _platform_desktop,
		"Custom Light effects: forward spill from plasma-weapon prongs." },
	{ "display.vehicle_lighting", _config_boolean, "false", "HALO_VEHICLE_LIGHTING", _environment_value, _platform_desktop,
		"Custom Light effects: vehicle engine/headlight illumination." },
	{ "display.world_lighting", _config_boolean, "false", "HALO_WORLD_LIGHTING", _environment_value, _platform_desktop,
		"Custom Light effects: visible powerup/teleporter illumination." },
	{ "display.doors_block_light", _config_boolean, "true", "HALO_DOORS_BLOCK_LIGHT", _environment_value,
		_platform_all,
		"A closed door stops a light behind it from lighting your side, such as\n"
		"a plasma bolt in the next room. false lets the light through, as on\n"
		"the Xbox." },
	{ "display.particle_limit", _config_integer, DEFAULT_PARTICLE_LIMIT, "HALO_PARTICLE_LIMIT", _environment_value,
		_platform_all,
		"The most particles alive at once: sparks, smoke, casings and debris.\n"
		"When it is full, the oldest goes to make room for a new one. The Xbox's\n"
		"limit was 1024. 0 uses the port's own 8192, which a 64-player firefight\n"
		"fills. Every particle costs CPU and GPU time. The default is 2048 on the\n"
		"Switch and 4096 elsewhere. Changes at once." },
	{ "display.particle_ticks", _config_boolean, DEFAULT_PARTICLE_TICKS, "HALO_PARTICLE_TICKS", _environment_value,
		_platform_all,
		"Move the particles that are not attached to an object once a 30 Hz\n"
		"tick, as on the Xbox, and draw them smoothly between ticks. That saves\n"
		"two in three of their collision tests at 60 frames a second, and more\n"
		"at 120. false moves them every frame, which is smoother at high\n"
		"refresh rates. The default is false on the desktop and true on the\n"
		"consoles. Takes effect at the next map." },
	{ "display.dynamic_light_limit", _config_integer, DEFAULT_DYNAMIC_LIGHT_LIMIT, "HALO_DYNAMIC_LIGHT_LIMIT",
		_environment_value, _platform_all | _platform_xbox,
		"The most dynamic lights that light the level at once, like muzzle\n"
		"flashes, plasma and explosions. The biggest on screen light the walls\n"
		"and floor. The rest light only the objects near them. 0 means no limit,\n"
		"as on the Xbox. Each light redraws the level it reaches twice, and in a\n"
		"big firefight that is most of the GPU's time. The default is 0 on the\n"
		"desktop and the original Xbox, and 8 on the other consoles. Changes at\n"
		"once." },
	{ "display.specular_light_limit", _config_integer, DEFAULT_SPECULAR_LIGHT_LIMIT, "HALO_SPECULAR_LIGHT_LIMIT",
		_environment_value, _platform_all | _platform_xbox,
		"Of those lights, the most that also add their shine to metal and wet\n"
		"floors. The first-person weapon's go first, then the biggest on screen.\n"
		"The others still light the level, without the shine. 0 means no limit,\n"
		"as on the Xbox. Near lights' shine is the costliest pass in a firefight.\n"
		"The default is 0 on the desktop and the original Xbox, and 2 on the\n"
		"other consoles. Changes at once." },
	{ "display.texture_decode", _config_string, "\"auto\"", "HALO_TEXTURE_DECODE", _environment_value,
		_platform_android,
		"Where compressed textures are unpacked: \"gpu\" or \"cpu\". \"cpu\"\n"
		"uses more memory. \"auto\" picks \"cpu\" on Adreno graphics and \"gpu\"\n"
		"on others." },
#ifdef HALO_SWITCH_CONSOLE
	/* the Switch's (port/switch): read by the deko3d renderer in the guest
	(port/switch/guest/d3d8_dk.c) and by the host from config.toml itself */
	{ "display.big_sprite_limit", _config_integer, "8", "HALO_BIG_SPRITE_LIMIT", _environment_value, _platform_android,
		"The most big sprites drawn in a frame. A big sprite covers more than\n"
		"half the view, so each is a layer over most of the screen. The Xbox's\n"
		"limit is 11. The Halo level's falls have 11 sheets of mist.\n"
		"Changes at once." },
	{ "display.dynamic_resolution", _config_boolean, "false", "HALO_DYNAMIC_RESOLUTION", _environment_value,
		_platform_android,
		"Draw one step lower when the GPU would keep the game under 55 frames a\n"
		"second for half a second: 1080 to 900, 900 to 720, 720 to 480, and\n"
		"never lower. Go back up once a frame fits in 90% of a 60 Hz frame for\n"
		"a second. Changes at once." },
#endif
#ifdef HALO_CONSOLE_NATIVE_RENDERER
#ifdef HALO_CONSOLE_NATIVE_RENDERER_FIRST
#define HALO_CONSOLE_NATIVE_RENDERER_DEFAULT "\"native\""
#else
#define HALO_CONSOLE_NATIVE_RENDERER_DEFAULT "\"gl\""
#endif
	{ "display.renderer", _config_string, HALO_CONSOLE_NATIVE_RENDERER_DEFAULT, "HALO_RENDERER", _environment_value,
		_platform_console_gl,
		"What draws the game. \"native\" is the console's own renderer, which we\n"
		"are testing. \"gl\" is the renderer over the OpenGL layer, as before.\n"
		"If the native one can't start, the game draws with \"gl\".\n"
		"Read when Fractum Halo starts." },
#endif
#ifdef HALO_VULKAN
	{ "display.renderer", _config_string, "\"gl\"", "HALO_RENDERER", _environment_value, _platform_android,
		"How the game draws: \"gl\" (OpenGL ES over the phone's driver) or \"vulkan\"\n"
		"(over display.vk_driver; OpenGL ES if Vulkan cannot start). Takes effect the\n"
		"next time the game starts. See the Android README, \"Graphics: OpenGL ES and\n"
		"Vulkan\"." },
	{ "display.vk_driver", _config_string, "\"\"", "HALO_VK_DRIVER", _environment_value, _platform_android,
		"The Vulkan driver the Vulkan renderer runs on: empty for the phone's own;\n"
		"\"auto\" for Turnip, the open-source driver, on an Adreno GPU (the app\n"
		"downloads the build for its series; the phone's own on any other GPU); or the\n"
		"name of a driver archive (an adrenotools zip) left in the game's folder. One\n"
		"that does not load is logged and the phone's own is used." },
#endif
#ifdef HALO_BGFX
	{ "display.renderer", _config_string, "\"gl\"", "HALO_RENDERER", _environment_value, _platform_desktop,
		"What draws the game. \"gl\" is OpenGL, the default. \"bgfx\" is a new\n"
		"renderer we are testing: Metal on macOS, Vulkan on Windows and Linux.\n"
#ifndef __APPLE__
		"On Windows and Linux, \"vulkan\" also selects bgfx's Vulkan backend.\n"
#endif
#ifdef _WIN32
		"On Windows, \"d3d11\" draws with Direct3D 11 instead, for testing on\n"
		"computers whose Vulkan is missing or bad.\n"
#endif
		"If it can't start, the game draws with OpenGL. Set \"gl\" to go back.\n"
		"Read when Fractum Halo starts." },
	{ "display.crt_filter", _config_boolean, "false", "HALO_CRT_FILTER", _environment_set_is_true, _platform_desktop,
		"Put a CRT look over the picture: scanlines, curvature and a phosphor\n"
		"mask. Only the bgfx renderer has it for now." },
#ifndef __APPLE__
	{ "display.vulkan_blocklist", _config_boolean, "true", "HALO_VULKAN_BLOCKLIST", _environment_value,
		_platform_desktop,
		"With the bgfx renderer, skip Vulkan drivers known to be broken or slow\n"
		"on older computers and draw with OpenGL instead. Set false to try\n"
		"Vulkan anyway. Read when Chupathingy starts." },
#endif
#endif

#ifdef HALO_OPENXR
	{ "vr.enabled", _config_boolean, "false", "HALO_VR", _environment_value, _platform_desktop,
		"Windows64 OpenXR/Vulkan mode. Start with --vr to enable it for one session.\n"
		"Off by default. Requires a build configured with --with-openxr." },
	{ "vr.left_click", _config_string, "\"auto\"", "HALO_VR_LEFT_CLICK", _environment_value, _platform_desktop,
		"Left stick click in controller aim. Auto follows the stick role. Voice and pause take priority." },
	{ "vr.right_click", _config_string, "\"auto\"", "HALO_VR_RIGHT_CLICK", _environment_value, _platform_desktop,
		"Right stick click in controller aim. Auto follows the stick role. Voice and pause take priority." },
	{ "vr.left_primary", _config_string, "\"use\"", "HALO_VR_LEFT_PRIMARY", _environment_value, _platform_desktop,
		"Left Primary in VR. Choose from jump, switch, use, reload, melee, zoom, crouch, flashlight, grenade_type, toggle_hud, set_height, off." },
	{ "vr.left_secondary", _config_string, "\"switch\"", "HALO_VR_LEFT_SECONDARY", _environment_value, _platform_desktop,
		"Left Secondary in VR. Choose from jump, switch, use, reload, melee, zoom, crouch, flashlight, grenade_type, toggle_hud, set_height, off." },
	{ "vr.right_primary", _config_string, "\"jump\"", "HALO_VR_RIGHT_PRIMARY", _environment_value, _platform_desktop,
		"Right Primary in VR. Choose from jump, switch, use, reload, melee, zoom, crouch, flashlight, grenade_type, toggle_hud, set_height, off." },
	{ "vr.right_secondary", _config_string, "\"reload\"", "HALO_VR_RIGHT_SECONDARY", _environment_value, _platform_desktop,
		"Right Secondary in VR. Choose from jump, switch, use, reload, melee, zoom, crouch, flashlight, grenade_type, toggle_hud, set_height, off." },
	{ "vr.mirror_eye", _config_string, "\"right\"", "HALO_VR_MIRROR_EYE", _environment_value, _platform_desktop,
		"Desktop Mirror in VR. Choose left, right or off. Off skips gameplay copies and keeps menus visible." },
	{ "vr.right_gun_pitch", _config_real, "0.0", "HALO_VR_RIGHT_GUN_PITCH", _environment_value, _platform_desktop,
		"Right controller gun pitch in degrees (-45 to 45). Positive values raise the muzzle." },
	{ "vr.right_gun_yaw", _config_real, "0.0", "HALO_VR_RIGHT_GUN_YAW", _environment_value, _platform_desktop,
		"Right controller gun yaw in degrees (-45 to 45). Positive values turn the muzzle right." },
	{ "vr.right_gun_roll", _config_real, "0.0", "HALO_VR_RIGHT_GUN_ROLL", _environment_value, _platform_desktop,
		"Right controller gun roll in degrees (-45 to 45). Positive values tilt the top of the gun right." },
	{ "vr.left_gun_pitch", _config_real, "0.0", "HALO_VR_LEFT_GUN_PITCH", _environment_value, _platform_desktop,
		"Left controller gun pitch in degrees (-45 to 45). Positive values raise the muzzle." },
	{ "vr.left_gun_yaw", _config_real, "0.0", "HALO_VR_LEFT_GUN_YAW", _environment_value, _platform_desktop,
		"Left controller gun yaw in degrees (-45 to 45). Positive values turn the muzzle right." },
	{ "vr.left_gun_roll", _config_real, "0.0", "HALO_VR_LEFT_GUN_ROLL", _environment_value, _platform_desktop,
		"Left controller gun roll in degrees (-45 to 45). Positive values tilt the top of the gun right." },
	{ "vr.smooth_turn_speed", _config_real, "1.0", "HALO_VR_SMOOTH_TURN_SPEED", _environment_value, _platform_desktop,
		"Smooth turn stick speed with tracked weapon aim (0.25 to 2 times native)." },
	{ "vr.direction_smoothing", _config_real, "-1.0", "HALO_VR_DIRECTION_SMOOTHING", _environment_value, _platform_desktop,
		"Hand 3DOF unzoomed smoothing in milliseconds (0 to 100, -1 uses Unzoomed Smoothing)." },
	{ "vr.direction_scope_size", _config_real, "0.0", "HALO_VR_DIRECTION_SCOPE_SIZE", _environment_value, _platform_desktop,
		"Hand 3DOF zoom window scale (0.75 to 1.5, 0 uses the normal scope size)." },
	{ "vr.hip_smoothing", _config_real, "0.0", "HALO_VR_HIP_SMOOTHING", _environment_value, _platform_desktop,
		"Unzoomed controller smoothing in milliseconds (0 to 100). Zero disables it." },
	{ "vr.second_zoom_smoothing", _config_real, "-1.0", "HALO_VR_SECOND_ZOOM_SMOOTHING", _environment_value, _platform_desktop,
		"Higher zoom smoothing in milliseconds. -1 uses Zoom Smoothing, 0 disables it." },
	{ "vr.swap_distance", _config_real, "0.20", "HALO_VR_SWAP_DISTANCE", _environment_value, _platform_desktop,
		"Maximum controller separation in metres for Switch Hands (0.10 to 0.40)." },
	{ "vr.pistol_forward", _config_real, "0.0", "HALO_VR_PISTOL_FORWARD", _environment_value, _platform_desktop,
		"Tracked pistol sight adjustment in cm, forward (-10 to 10). Right mirrors for the left hand." },
	{ "vr.pistol_up", _config_real, "0.0", "HALO_VR_PISTOL_UP", _environment_value, _platform_desktop,
		"Tracked pistol sight adjustment in cm, up (-10 to 10). Right mirrors for the left hand." },
	{ "vr.pistol_right", _config_real, "0.0", "HALO_VR_PISTOL_RIGHT", _environment_value, _platform_desktop,
		"Tracked pistol sight adjustment in cm, right (-10 to 10). Right mirrors for the left hand." },
	{ "vr.sniper_forward", _config_real, "0.0", "HALO_VR_SNIPER_FORWARD", _environment_value, _platform_desktop,
		"Tracked sniper sight adjustment in cm, forward (-10 to 10). Right mirrors for the left hand." },
	{ "vr.sniper_up", _config_real, "0.0", "HALO_VR_SNIPER_UP", _environment_value, _platform_desktop,
		"Tracked sniper sight adjustment in cm, up (-10 to 10). Right mirrors for the left hand." },
	{ "vr.sniper_right", _config_real, "0.0", "HALO_VR_SNIPER_RIGHT", _environment_value, _platform_desktop,
		"Tracked sniper sight adjustment in cm, right (-10 to 10). Right mirrors for the left hand." },
	{ "vr.rocket_forward", _config_real, "0.0", "HALO_VR_ROCKET_FORWARD", _environment_value, _platform_desktop,
		"Tracked rocket sight adjustment in cm, forward (-10 to 10). Right mirrors for the left hand." },
	{ "vr.rocket_up", _config_real, "0.0", "HALO_VR_ROCKET_UP", _environment_value, _platform_desktop,
		"Tracked rocket sight adjustment in cm, up (-10 to 10). Right mirrors for the left hand." },
	{ "vr.rocket_right", _config_real, "0.0", "HALO_VR_ROCKET_RIGHT", _environment_value, _platform_desktop,
		"Tracked rocket sight adjustment in cm, right (-10 to 10). Right mirrors for the left hand." },
	{ "vr.zoom_smoothing", _config_real, "0.0", "HALO_VR_ZOOM_SMOOTHING", _environment_value, _platform_desktop,
		"Controller aim smoothing while zoomed in milliseconds (0 to 100). Zero disables it." },
	{ "vr.scope_size", _config_real, "1.0", "HALO_VR_SCOPE_SIZE", _environment_value, _platform_desktop,
		"Zoom window size multiplier from 0.75 to 1.5." },
	{ "vr.hud_curvature", _config_real, "1.0", "HALO_VR_HUD_CURVATURE", _environment_value, _platform_desktop,
		"HUD arc strength from 0 (flat) to 1 (full) when Curved HUD is enabled." },
	{ "vr.curved_hud", _config_boolean, "false", "HALO_VR_CURVED_HUD", _environment_value, _platform_desktop,
		"Curve tracked HUD readouts independently of menus and the world reticle." },
	{ "vr.menu_pointer", _config_boolean, "false", "HALO_VR_MENU_POINTER", _environment_value, _platform_desktop,
		"Point and press the trigger to select. If the weapon hand loses tracking,\n"
		"the other tracked controller can point. Release before clicking." },
	{ "vr.curved_menu", _config_boolean, "false", "HALO_VR_CURVED_MENU", _environment_value, _platform_desktop,
		"Curve menu panels on OpenXR runtimes with cylinder support. Cinematics stay flat." },
	{ "vr.menu_width", _config_real, "1.5", "HALO_VR_MENU_WIDTH", _environment_value, _platform_desktop,
		"Width of the menu and cinematic panel in metres, 1 to 2." },
	{ "vr.left_melee_speed", _config_real, "2.3", "HALO_VR_LEFT_MELEE_SPEED", _environment_value, _platform_desktop,
		"Minimum swing speed in m/s (1 to 5, -1 disables this hand)." },
	{ "vr.right_melee_speed", _config_real, "2.3", "HALO_VR_RIGHT_MELEE_SPEED", _environment_value, _platform_desktop,
		"Minimum swing speed in m/s (1 to 5, -1 disables this hand)." },
	{ "vr.left_holster_radius", _config_real, "0.20", "HALO_VR_LEFT_HOLSTER_RADIUS", _environment_value, _platform_desktop,
		"Holster activation radius in metres (0.10 to 0.35, -1 disables this hand)." },
	{ "vr.left_holster_forward", _config_real, "0.0", "HALO_VR_LEFT_HOLSTER_FORWARD", _environment_value, _platform_desktop,
		"Holster gesture offset forward in cm (-20 to 20)." },
	{ "vr.left_holster_out", _config_real, "0.0", "HALO_VR_LEFT_HOLSTER_OUT", _environment_value, _platform_desktop,
		"Holster gesture offset out in cm (-20 to 20)." },
	{ "vr.left_holster_up", _config_real, "0.0", "HALO_VR_LEFT_HOLSTER_UP", _environment_value, _platform_desktop,
		"Holster gesture offset up in cm (-20 to 20)." },
	{ "vr.right_holster_radius", _config_real, "0.20", "HALO_VR_RIGHT_HOLSTER_RADIUS", _environment_value, _platform_desktop,
		"Holster activation radius in metres (0.10 to 0.35, -1 disables this hand)." },
	{ "vr.right_holster_forward", _config_real, "0.0", "HALO_VR_RIGHT_HOLSTER_FORWARD", _environment_value, _platform_desktop,
		"Holster gesture offset forward in cm (-20 to 20)." },
	{ "vr.right_holster_out", _config_real, "0.0", "HALO_VR_RIGHT_HOLSTER_OUT", _environment_value, _platform_desktop,
		"Holster gesture offset out in cm (-20 to 20)." },
	{ "vr.right_holster_up", _config_real, "0.0", "HALO_VR_RIGHT_HOLSTER_UP", _environment_value, _platform_desktop,
		"Holster gesture offset up in cm (-20 to 20)." },
	{ "vr.melee_hand", _config_string, "\"dominant\"", "HALO_VR_MELEE_HAND", _environment_value, _platform_desktop,
		"Motion melee uses the dominant grip by default. Either permits the free grip when unoccupied." },
	{ "vr.tracked_scope", _config_boolean, "false", "HALO_VR_TRACKED_SCOPE", _environment_value, _platform_desktop,
		"With Zoom Window enabled, place the image at the tracked weapon sight instead of on the aim ray." },
	{ "vr.scope_window", _config_boolean, "false", "HALO_VR_SCOPE_WINDOW", _environment_value, _platform_desktop,
		"Experimental: draw native zoom in an inset over both eyes. Adds one scene pass while zoomed." },
	{ "vr.movement", _config_string, "\"head\"", "HALO_VR_MOVEMENT", _environment_value, _platform_desktop,
		"Walking follows the selected tracked heading. Lost hand tracking restores headset heading." },
	{ "vr.brace_reach", _config_real, "0.0", "HALO_VR_BRACE_REACH", _environment_value, _platform_desktop,
		"Maximum grip separation in metres for long guns without a support marker (0.2 to 1.2). Zero uses stock reach." },
	{ "vr.grip_toggle", _config_boolean, "false", "HALO_VR_GRIP_TOGGLE", _environment_value, _platform_desktop,
		"Hold or toggle equipped weapons, bracing, magazines and charging handles.\n"
		"With Toggle, squeeze once to grip and again to release." },
	{ "vr.hand_swap", _config_boolean, "false", "HALO_VR_HAND_SWAP", _environment_value, _platform_desktop,
		"Hold controllers near each other and click the support stick with its grip squeezed. Release controls after switching." },
	{ "vr.left_light_radius", _config_real, "-1.0", "HALO_VR_LEFT_LIGHT_RADIUS", _environment_value, _platform_desktop,
		"Left flashlight gesture in metres (0.10 to 0.35). -1 follows the free hand, zero disables this side." },
	{ "vr.right_light_radius", _config_real, "-1.0", "HALO_VR_RIGHT_LIGHT_RADIUS", _environment_value, _platform_desktop,
		"Right flashlight gesture in metres (0.10 to 0.35). -1 follows the free hand, zero disables this side." },
	{ "vr.head_light", _config_boolean, "false", "HALO_VR_HEAD_LIGHT", _environment_value, _platform_desktop,
		"Bring a controller beside the visor to toggle the light. Auto follows the free hand. Move away to rearm." },
	{ "vr.grenade_hand", _config_boolean, "false", "HALO_VR_GRENADE_HAND", _environment_value, _platform_desktop,
		"Free hand aims grenades. Network games use native facing during the throw and keep the host release point." },
	{ "vr.grip_throttle", _config_boolean, "false", "HALO_VR_GRIP_THROTTLE", _environment_value, _platform_desktop,
		"With grip steering enabled, push both grips forward to drive or pull back to reverse. Release to recenter." },
	{ "vr.grip_steering", _config_boolean, "false", "HALO_VR_GRIP_STEERING", _environment_value, _platform_desktop,
		"Hold both grips to center. Tilt like a steering wheel in a jeep or turn\n"
		"the handlebars on a scout. Release either to reset. Stick turn overrides.\n"
		"Keep both grips free of push-to-talk." },
	{ "vr.vehicle_yaw", _config_real, "1.0", "HALO_VR_VEHICLE_YAW", _environment_value, _platform_desktop,
		"Horizontal seated look multiplier for tracked play." },
	{ "vr.vehicle_pitch", _config_real, "1.0", "HALO_VR_VEHICLE_PITCH", _environment_value, _platform_desktop,
		"Vertical seated look multiplier for tracked play." },
	{ "vr.hand_move_angle", _config_real, "0.0", "HALO_VR_HAND_MOVE_ANGLE", _environment_value, _platform_desktop,
		"Hand-relative walking offset in degrees, positive left (-180 to 180). Does not rotate aim." },
	{ "vr.reticle_scale", _config_real, "0.5", "HALO_VR_RETICLE_SCALE", _environment_value, _platform_desktop,
		"Unzoomed VR crosshair size about the projected aim point (0.25 to 2)." },
	{ "vr.reticle_distance", _config_real, "0.0", "HALO_VR_RETICLE_DISTANCE", _environment_value, _platform_desktop,
		"Unzoomed crosshair depth in metres. Zero tracks the hit point. Negative hides it." },
	{ "vr.readout_size", _config_real, "1.25", "HALO_VR_READOUT_SIZE", _environment_value, _platform_desktop,
		"Scale corner readouts and chat within the VR HUD (1.0 to 1.5)." },
	{ "vr.waypoint_size", _config_real, "0.45", "HALO_VR_WAYPOINT_SIZE", _environment_value, _platform_desktop,
		"VR waypoint size including distance labels (0.25 to 1.0)." },
	{ "vr.hud_distance", _config_real, "1.5", "HALO_VR_HUD_DISTANCE", _environment_value, _platform_desktop,
		"Convergence distance of the HUD and zoom window in metres. Zero uses parallel rays." },
	{ "vr.menu_distance", _config_real, "1.5", "HALO_VR_MENU_DISTANCE", _environment_value, _platform_desktop,
		"Distance to the head-locked menu in metres." },
	{ "vr.aim", _config_string, "\"controller\"", "HALO_VR_AIM", _environment_value, _platform_desktop,
		"Optional OpenXR aim: \"gamepad\" retains native stick aiming;\n"
		"\"controller\" uses the dominant-hand aim pose on foot in first person.\n"
		"\"controller_3dof\" uses hand rotation for facing. Local tracked shots start at the muzzle. Zoom Window follows the aim ray.\n"
		"\"gamepad_3dof\" uses stick aim and rotation-only viewing at native eye height.\n"
		"Walking follows the headset unless a movement hand is selected.\n"
		"Turn the dominant hand to aim independently. Gamepad weapons retain\n"
		"native body aim. Unzoomed on-foot reticles project the native\n"
		"firing ray per eye. Grip calibration, physical scopes and interactions\n"
		"remain unfinished or unverified.\n"
		"Vehicle aiming keeps native controls." },
	{ "vr.resolution_scale", _config_real, "1.0", "HALO_VR_RESOLUTION_SCALE", _environment_value,
		_platform_desktop,
		"OpenXR eye image scale relative to the runtime recommendation (0.25 to 2.0).\n"
		"Lower values reduce headset rendering cost. Read at start-up." },
	{ "vr.hud_size", _config_real, "0.0", "HALO_VR_HUD_SIZE", _environment_value, _platform_desktop,
		"OpenXR gameplay HUD width in degrees (20 to 120), limited by the shared\n"
		"view of both eyes. 0 fits up to 76 degrees. -1 hides readouts. Menus and cutscenes\n"
		"keep their own sizing." },
	{ "vr.weapon_grab", _config_boolean, "false", "HALO_VR_WEAPON_GRAB", _environment_value, _platform_desktop,
		"Grip to draw or pick up within 24 cm. Holster either gun by releasing (Hold) or squeezing again (Toggle).\n"
		"Toggle mode uses a second squeeze instead. Aim down and press Switch while gripping to drop.\n"
		"Push-to-talk has priority. Native inventory and pickup rules still apply." },
	{ "vr.world_grip", _config_boolean, "false", "HALO_VR_WORLD_GRIP", _environment_value, _platform_desktop,
		"Optional controller aim: squeeze the weapon-hand grip near a vehicle seat\n"
		"or device. Push loose items solo or in co-op when enabled on both peers.\n"
		"Grip push-to-talk retains priority. The Action button remains available." },
	{ "vr.holsters", _config_boolean, "false", "HALO_VR_HOLSTERS", _environment_value, _platform_desktop,
		"Shows the next stowed weapon in VR. Reach over the weapon-hand shoulder or\n"
		"to the weapon-hand hip and squeeze to select the next stowed weapon.\n"
		"The normal weapon-switch button and native ready animation still work.\n"
		"Reserves the weapon hand's BLACK action. Grip push-to-talk has priority." },
	{ "vr.melee_gesture", _config_boolean, "false", "HALO_VR_MELEE_GESTURE", _environment_value, _platform_desktop,
		"Optional on-foot OpenXR controller aim: move the tracked weapon hand\n"
		"while squeezing its grip to use the native melee action. The normal\n"
		"melee button and grip push-to-talk retain priority." },
	{ "vr.height", _config_string, "\"standing\"", "HALO_VR_HEIGHT", _environment_value, _platform_desktop,
		"Standing fits the native visor to the room floor. Real Size fits the on-foot avatar to\n"
		"standing eye height and shares approximate size in co-op. Seated uses recenter height.\n"
		"Headset and eye resolution changes require restarting OpenXR on Vulkan." },
	{ "vr.hands", _config_string, "\"arms\"", "HALO_VR_HANDS", _environment_value, _platform_desktop,
		"Controller aim: floating shows tracked hands only. arms adds the animated arm rig." },
	{ "vr.floor_trim", _config_real, "0.0", "HALO_VR_FLOOR_TRIM", _environment_value, _platform_desktop,
		"Tracked floor adjustment on foot in metres (-0.10 to +0.10). Positive raises the game floor. Standing visor height stays fixed." },
	{ "vr.standing_trim", _config_real, "0.0", "HALO_VR_STANDING_TRIM", _environment_value, _platform_desktop,
		"Head camera height on foot, relative to the visor (-0.20 to +0.60 metres). Zero restores the native height. The tracked floor stays fixed." },
	{ "vr.crouch_drop", _config_real, "0.35", "HALO_VR_CROUCH_DROP", _environment_value, _platform_desktop,
		"Physical crouch threshold below recentered eye height in metres (0.15 to 0.50)." },
	{ "vr.physical_crouch", _config_boolean, "false", "HALO_VR_PHYSICAL_CROUCH", _environment_value, _platform_desktop,
		"Optional OpenXR controller aim. Lower your headset below the recentered\n"
		"height by Crouch Drop. Rise 20% of that distance to release. Recenter at your normal\n"
		"play height. Uses native on-foot crouch and retains the crouch button." },
	{ "vr.physical_jump", _config_boolean, "true", "HALO_VR_PHYSICAL_JUMP", _environment_value, _platform_desktop,
		"Standing room-scale play. A quick upward movement sends a single native jump. The jump button remains available." },
	{ "vr.left_palm_roll", _config_real, "20.0", "HALO_VR_LEFT_PALM_ROLL", _environment_value, _platform_desktop,
		"Free left palm roll in degrees (-45 to 45). Zero retains the uncorrected hand. Weapon aim is unchanged." },
	{ "vr.helmet_rim", _config_boolean, "true", "HALO_VR_HELMET_RIM", _environment_value, _platform_desktop,
		"Draw a peripheral armored visor rim in first person. Excludes menus and scope insets." },
	{ "vr.rack_slide", _config_boolean, "true", "HALO_VR_RACK_SLIDE", _environment_value, _platform_desktop,
		"Manual Reload: after inserting a magazine, release the grip, grab the slide\n"
		"or charging handle above the magazine, pull back and release. Rockets and shells excluded." },
	{ "vr.manual_reload", _config_boolean, "false", "HALO_VR_MANUAL_RELOAD", _environment_value, _platform_desktop,
		"Optional OpenXR controller aim. Squeeze the support grip at the hip\n"
		"(shoulder for rocket tubes), then move it to the weapon's magazine node.\n"
		"Tap Reload for normal reload. Hold Reload to eject, then pull out and release the magazine.\n"
		"Holster your primary to reload a drawn sidearm with the free hand.\n"
		"Reserves the support grip's WHITE action. Grip push-to-talk has priority.\n"
		"Shell-fed weapons and weapons without a magazine node use button reload." },
	{ "vr.host_dual_wield", _config_boolean, "false", "HALO_VR_HOST_DUAL_WIELD", _environment_value, _platform_desktop,
		"Host: permit tracked second weapons in cooperative campaign on compatible peers." },
	{ "vr.dual_wield", _config_boolean, "true", "HALO_VR_DUAL_WIELD", _environment_value, _platform_desktop,
		"Solo or host-enabled co-op. Free grip + Switch draws or stows a sidearm.\nBind Reload on each hand for separate reloads, or on one for all drawn guns." },
	{ "vr.two_handed", _config_boolean, "true", "HALO_VR_TWO_HANDED", _environment_value, _platform_desktop,
		"Optional controller aim: squeeze the support grip near a long gun's\n"
		"foregrip to brace native aim and the existing weapon model together.\n"
		"Release or bring both grips together to detach. Release and squeeze\n"
		"again to reattach. Cup a pistol with the support hand to brace it.\n"
		"Reserves the support grip's native WHITE-button action during gameplay;\n"
		"assigned grip push-to-talk retains priority. Enabled by default.\n"
		"Reuses OpenH1's reach, smoothing and blend; no damage/recoil or packet\n"
		"changes. Hand calibration and headset/gameplay acceptance unverified." },
	{ "vr.dominant_hand", _config_string, "\"right\"", "HALO_VR_DOMINANT_HAND", _environment_value, _platform_desktop,
		"With controller aim, \"left\" uses the left hand for weapon aim, fire,\n"
		"weapon posing and rumble. Default/right/unknown values keep the right.\n"
		"In local play, squeeze the free grip and press Switch Weapon to pair a\n"
		"carried hip sidearm. Repeat to stow it. Face buttons and PTT stay physical.\n"
		"Reuses OpenH1's dominant-hand policy. Release controls before switching." },
	{ "vr.swap_sticks", _config_string, "\"auto\"", "HALO_VR_SWAP_STICKS", _environment_value, _platform_desktop,
		"Controller aim: \"yes\" swaps move/turn sticks and their clicks;\n"
		"\"no\" keeps left movement/right turning. Auto/unknown values follow\n"
		"the dominant hand. Gamepad aim and menus keep native layout. Snap\n"
		"turning follows the selected physical turn stick. Unverified hardware." },
	{ "vr.haptics", _config_real, "1.0", "HALO_VR_HAPTICS", _environment_value, _platform_desktop,
		"OpenXR controller vibration strength from 0 (off) to 1 (full).\n"
		"Applies to interaction feedback and rumble on both hands." },
	{ "vr.shoulders", _config_string, "\"0.19, -0.20, -0.07\"", "HALO_VR_SHOULDERS", _environment_value,
		_platform_desktop,
		"GoatH1 shoulder offset in metres from the headset, outward, up, forward.\n"
		"The first coordinate is mirrored per arm. Each must be in -1..1." },
	{ "vr.weapon_offset", _config_string, "\"0.15, -0.22, 0.30\"", "HALO_VR_WEAPON_OFFSET", _environment_value,
		_platform_desktop,
		"With controller aim, approximate native weapon grip from its animation\n"
		"camera in metres: \"right, up, forward\". Reuses OpenH1's setting and\n"
		"defaults. Each value must be within -1..1; invalid values use defaults.\n"
		"Lateral calibration is mirrored for the left weapon hand.\n"
		"Native models/animations are reused. Grip alignment, standalone hands,\n"
		"two-hand support and physical reload/grenade actions are unverified or\n"
		"unfinished. Optional Windows64 OpenXR builds only." },
	{ "vr.turn", _config_string, "\"smooth\"", "HALO_VR_TURN", _environment_value, _platform_desktop,
		"With controller aim, \"snap\" adapts OpenH1's selected-turn-stick\n"
		"steps. Return below 0.3 before another push above 0.7. \"smooth\" and\n"
		"other values keep native profile turning (the existing default).\n"
		"A centered XR stick keeps native look input; while deflected it owns\n"
		"snap-mode turning. Menus, tracking loss and world changes require a\n"
		"neutral stick before rearming. Vehicles/gamepad aim keep native controls.\n"
		"Optional Windows64 OpenXR source only, unverified." },
	{ "vr.snap_turn_angle", _config_real, "30.0", "HALO_VR_SNAP_TURN_ANGLE", _environment_value, _platform_desktop,
		"Controller snap-turn degrees, 1 to 180. Invalid/non-finite values use\n"
		"OpenH1's 30-degree default. Existing native facing carries the turn;\n"
		"no new network fields or simulation rate. Source only, unverified." },
	{ "vr.push_to_talk", _config_string, "\"off\"", "HALO_VR_PUSH_TO_TALK", _environment_value, _platform_desktop,
		"Optional XR voice button: \"left_grip\", \"right_grip\", \"left_stick\" or\n"
		"\"right_stick\" (stick click). Off/unknown values leave native controls.\n"
		"Requires audio.voice_chat = \"push_to_talk\"; does not enable voice chat.\n"
		"Reserves that button in gameplay and feeds the existing PTT action,\n"
		"without sending a D-pad vote or adding another voice/network path.\n"
		"Release before talking after focus/tracking, binding or menu ownership\n"
		"changes. Both-stick pause and native menu controls retain priority.\n"
		"Off by default. Windows64 OpenXR source only; unverified on hardware." },
#endif

	/* ---- audio */
	{ "audio.volume", _config_real, "1.0", "HALO_VOLUME", _environment_value, _platform_all,
		"The volume of everything, from 0.0 to 1.0." },
	{ "audio.music_volume", _config_real, "1.0", "HALO_MUSIC_VOLUME", _environment_value, _platform_all | _platform_xbox,
		"The music's volume, from 0.0 to 1.0." },
	{ "audio.effects_volume", _config_real, "1.0", "HALO_EFFECTS_VOLUME", _environment_value, _platform_all | _platform_xbox,
		"The volume of effects and speech, from 0.0 to 1.0." },
	{ "audio.enabled", _config_boolean, "true", "HALO_NO_AUDIO", _environment_set_is_false, _platform_all,
		"Play sound." },
	/* (audio.voice_device is kept for a voice output of its own, later:
	dsound_sdl.c's audio_device_named opens either) */
	{ "audio.channels", _config_string, "\"auto\"", "HALO_AUDIO_CHANNELS", _environment_value, _platform_desktop,
		"\"stereo\", \"5.1\" or \"7.1\". Surround works like the Xbox's Dolby\n"
		"Digital. \"auto\" picks 5.1 or 7.1 when the sound device has 6 or 8\n"
		"channels, and stereo otherwise. Read when Fractum Halo starts." },
	{ "audio.hrtf", _config_string, DEFAULT_AUDIO_HRTF, "HALO_AUDIO_HRTF", _environment_value, _platform_all,
		"Headphone 3D: 3D sound the way the Xbox made it, on headphones or TV\n"
		"stereo. \"on\" or \"off\". Turn it off if it sounds odd on your\n"
		"speakers. \"auto\" turns it on when the output's name says it is\n"
		"headphones. Stereo output only. \"xbox\": OpenCE's measured Xbox\n"
		"spatial filters instead, on stereo and surround outputs." },
	{ "audio.hit_sounds", _config_boolean, "false", "HALO_HIT_SOUNDS", _environment_value, _platform_all,
		"A short tone when your shot hits another player in multiplayer, as\n"
		"Halo PC had. false is the Xbox's: none. The tone is the map's own\n"
		"\"ting\"; on maps without one (the Xbox's), the ting from your own\n"
		"Custom Edition sounds.map in assets_halo/ce, else audio.hit_sound_file,\n"
		"else none." },
	{ "audio.hit_sound_file", _config_string, "\"\"", "HALO_HIT_SOUND_FILE", _environment_value, _platform_all,
		"A sound file (WAV 16-bit PCM, or Ogg Vorbis; its first 2 seconds\n"
		"play) for hit sounds on maps without a ting, when Custom Edition's\n"
		"sounds.map is not in assets_halo/ce. A name alone means a file in\n"
		"data/sounds next to the maps folder. Leave it empty for none." },
	{ "audio.doppler", _config_boolean, "true", "HALO_AUDIO_DOPPLER", _environment_value, _platform_all,
		"Shift the pitch of moving sounds, like a Warthog or a projectile going\n"
		"past, as the Xbox did. false keeps every sound at its own pitch." },
#ifdef HALO_CONSOLE_LIGHT_AUDIO
	/* (a console with one slow core: the sinc resampler and the reverb were
	two fifths of the Steam Link's processor) */
	{ "audio.reverb", _config_boolean, "false", "HALO_REVERB", _environment_value, _platform_all,
#else
	{ "audio.reverb", _config_boolean, "true", "HALO_REVERB", _environment_value, _platform_all,
#endif
		"Echo sounds to match the place you are in." },
	{ "audio.resampler", _config_string, "\"xbox\"", "HALO_AUDIO_RESAMPLER", _environment_value, _platform_all,
		"How sounds are converted to the output's rate: \"xbox\" models the Xbox;\n"
		"\"sinc\" uses a "
		"band-limited low pass; \"linear\" between neighbouring samples,\n"
		"brighter for the aliasing it lets through." },
	{ "audio.stereo_doppler", _config_boolean, "false", "HALO_STEREO_DOPPLER", _environment_value, _platform_all,
		"Shift the pitch of a stereo sound placed in the world (an engine, a\n"
		"rocket's flight) as it comes towards or goes away from the player, as\n"
		"3D sounds are; false plays them at their own pitch, as the Xbox did." },
#ifndef HALO_PORT_VOICE
	/* (OpenCE's voice chat's, network_voice.c: the browser build's alone, which
	has no Delta Peer; the desktop's and Android's voice chat is
	ChupathingyCE's, voice_game.c, whose settings these names are there) */
	{ "audio.voice_chat", _config_string, "\"push_to_talk\"", "HALO_VOICE_CHAT", _environment_value, _platform_all,
		"Talking in network games' voice chat: \"push_to_talk\" (while\n"
		"controls.push_to_talk is held; the microphone opens the first time),\n"
		"\"open_mic\" (whenever the microphone hears speech), or \"off\". Others'\n"
		"voices play whatever this is (audio.voice_volume 0 silences them)." },
	{ "audio.voice_volume", _config_real, "1.0", "HALO_VOICE_VOLUME", _environment_value, _platform_all,
		"The volume of the other players' voices (0 to 2)." },
#endif
	{ "audio.output_device", _config_string, "\"default\"", "HALO_AUDIO_OUTPUT_DEVICE", _environment_value,
		_platform_desktop,
		"Where the game's sound and the voices play: a device's name as Settings >\n"
		"Audio lists it, or \"default\" for the system's (also if it is not found)." },
	{ "audio.input_device", _config_string, "\"default\"", "HALO_AUDIO_INPUT_DEVICE", _environment_value,
		_platform_desktop,
		"The microphone voice chat listens to: a device's name as Settings >\n"
		"Audio lists it, or \"default\" for the system's (also if it is not found)." },
	{ "audio.buffer_frames", _config_integer, DEFAULT_AUDIO_BUFFER_FRAMES, "HALO_AUDIO_BUFFER_FRAMES", _environment_value,
		_platform_all,
		"The audio buffer in sample frames, from 64 to 8192. Raise it if the\n"
		"sound cuts out. Lower it for less delay." },
#ifdef HALO_PORT_VOICE_AUDIO
	/* ---- voice chat (port/linux/src/voice.c, port/linux/game/voice_game.c) */
	{ "audio.voice_chat", _config_string, "\"off\"", "HALO_VOICE_CHAT", _environment_value, _platform_all,
		"Voice chat: \"off\" (the default), \"push_to_talk\" (hold V, or the\n"
		"D-pad right) or \"open_mic\" (talks while you speak). The microphone\n"
		"opens only when you first talk. Voice goes through the game's host and\n"
		"is never recorded." },
	{ "audio.voice_channel", _config_string, "\"team\"", "HALO_VOICE_CHANNEL", _environment_value, _platform_all,
		"The channel you talk on: \"party\", \"team\", \"proximity\" (players\n"
		"near you, heard from where you are) or \"everyone\" (if the host\n"
		"allows it). B, or the D-pad left, switches it." },
	{ "audio.voice_volume", _config_real, "1.0", "HALO_VOICE_VOLUME", _environment_value, _platform_all,
		"The volume of other players' voices, from 0.0 to 2.0." },
	{ "audio.voice_volume_party", _config_real, "1.0", "HALO_VOICE_VOLUME_PARTY", _environment_value, _platform_all,
		"The party channel's volume, from 0.0 to 2.0. 0 turns it off." },
	{ "audio.voice_volume_team", _config_real, "1.0", "HALO_VOICE_VOLUME_TEAM", _environment_value, _platform_all,
		"The team channel's volume, from 0.0 to 2.0. 0 turns it off." },
	{ "audio.voice_volume_proximity", _config_real, "1.0", "HALO_VOICE_VOLUME_PROXIMITY", _environment_value,
		_platform_all,
		"The proximity channel's volume, from 0.0 to 2.0. 0 turns it off." },
	{ "audio.voice_volume_everyone", _config_real, "1.0", "HALO_VOICE_VOLUME_EVERYONE", _environment_value,
		_platform_all,
		"The everyone channel's volume, from 0.0 to 2.0. 0 turns it off." },
	{ "audio.voice_input_device", _config_string, "\"\"", "HALO_VOICE_INPUT_DEVICE", _environment_value,
		_platform_all,
		"The microphone, by its system name. Empty uses audio.input_device\n"
		"or the system's default. A missing named microphone leaves capture\n"
		"closed; choose default explicitly to use the system's microphone." },
	{ "audio.voice_open_mic_level", _config_real, "0.01", "HALO_VOICE_OPEN_MIC_LEVEL", _environment_value,
		_platform_all,
		"How loud you must be for open mic to send (0.001 to 1.0)." },
	{ "audio.voice_positional", _config_boolean, "true", "HALO_VOICE_POSITIONAL", _environment_value, _platform_all,
		"Hear proximity voices from where the players are, with the game's 3D\n"
		"sound (and Headphone 3D). false pans and fades them only." },
	{ "audio.voice_obstruction", _config_boolean, "false", "HALO_VOICE_OBSTRUCTION", _environment_value, _platform_all,
		"Optional, unverified proximity-voice obstruction using Halo's native BSP\n"
		"sound distances, visibility/collision queries and I3DL2 muffling. Requires\n"
		"voice_positional. Team/party radio is unaffected. Uses the applied native\n"
		"or optional XR head listener in the loaded BSP, with native-position\n"
		"fallback across solid walls. Connected-region acoustics remain unfinished.\n"
		"All new behavior is unverified. Off preserves existing voice behavior." },
#endif

	/* ---- input */
	{ "input.button_style", _config_string, "\"auto\"", "HALO_BUTTON_STYLE", _environment_value, _platform_all,
		"The controller buttons the prompts show: \"auto\" (the controller you\n"
		"use), or one style for every controller: \"duke\" (the original Xbox's),\n"
		"\"xbox\", \"xbox_360\", \"xbox_slim\" (the original Xbox's Controller S),\n"
		"\"playstation\" or \"switch\". The keyboard shows its keys.\n"
		"The Xbox menus show their own." },
	{ "input.button_look", _config_string, "\"gem\"", "HALO_BUTTON_LOOK", _environment_value, _platform_all,
		"The look of the menus' and the Guide's buttons: \"gem\", \"flat\" or\n"
		"\"dark_gems\" (the Duke's face buttons as the menus' own)." },
	{ "input.mouse_sensitivity", _config_real, "1.0", "HALO_MOUSE_SENSITIVITY", _environment_value, _platform_all,
		"How fast the view turns with the mouse." },
	{ "input.playstation_kernel_driver", _config_boolean, "false", "HALO_PLAYSTATION_KERNEL_DRIVER",
		_environment_value, _platform_desktop,
		"Linux: a PlayStation controller (DualSense, DualShock 4) through the\n"
		"kernel's driver of it (hid-playstation, hid-sony), which needs no setup;\n"
		"false: through SDL's own, which needs Steam's udev rules to open it. Read\n"
		"at start-up." },
	{ "input.mouse_vertical_sensitivity", _config_real, "0.0", "HALO_MOUSE_VERTICAL_SENSITIVITY", _environment_value,
		_platform_all,
		"How fast the view turns up and down with the mouse.\n"
		"0 uses input.mouse_sensitivity." },
	{ "input.invert_mouse", _config_boolean, "false", "HALO_MOUSE_INVERT", _environment_set_is_true, _platform_all,
		"Moving the mouse forward looks down." },
	{ "input.mouse_aim_assist", _config_boolean, "false", "HALO_MOUSE_AIM_ASSIST", _environment_value, _platform_all,
		"Give the mouse aim assist, as a controller has." },
	{ "input.keyboard_prompts", _config_boolean, "true", "HALO_KEYBOARD_PROMPTS", _environment_value, _platform_desktop,
		"Show keys in button prompts while you use the keyboard and mouse." },
	{ "input.touch_controls", _config_string, "\"on\"", "HALO_TOUCH_CONTROLS", _environment_value, _platform_android | _platform_web,
		"On-screen touch controls: \"on\" or \"off\". \"auto\" shows them only\n"
		"when no controller is connected. On Android, the carnage report's\n"
		"CONTINUE and LEAVE buttons follow the same rule (otherwise it shows its\n"
		"A and B prompt)." },
	{ "input.touch_aim_assist", _config_boolean, "true", "HALO_TOUCH_AIM_ASSIST", _environment_value, _platform_android | _platform_web,
		"The touch controls' swipe aiming gets a controller's aim assist: the\n"
		"aim slows over a target and follows a moving one. false: none, as a\n"
		"mouse (the bullets' own autoaim stays)." },
#ifdef HALO_PORT_GYRO_AIM
	/* gyro aiming (port/linux/src/gyro_aim.c, xinput_sdl.c): the
	controller's gyroscope, each local player from their own. Off by
	default; the Switch's defaults as they were */
	{ "input.gyro_aim", _config_string, "\"false\"", "HALO_GYRO_AIM", _environment_value, _platform_all,
		"Aim with the controller's gyroscope (a DualSense, DualShock 4, Switch\n"
		"Pro Controller or Joy-Con, the Steam Deck; on the Switch, the console\n"
		"held in your hands too). Each local player uses their own. \"true\"\n"
		"always aims with it, \"zoom\" only while zoomed in with a scope, and\n"
		"\"false\" never. Changes at once." },
	{ "input.gyro_sensitivity_horizontal", _config_real, "1.0", "HALO_GYRO_SENSITIVITY_HORIZONTAL",
		_environment_value, _platform_all,
		"How far the view turns left and right with the gyroscope, when\n"
		"input.gyro_aim is on. 1 is the sensor's own turn. From 0.25 to 10." },
	{ "input.gyro_sensitivity_vertical", _config_real, "1.0", "HALO_GYRO_SENSITIVITY_VERTICAL",
		_environment_value, _platform_all,
		"How far the view turns up and down with the gyroscope, when\n"
		"input.gyro_aim is on. 1 is the sensor's own turn. From 0.25 to 10." },
	{ "input.gyro_invert_horizontal", _config_boolean, "false", "HALO_GYRO_INVERT_HORIZONTAL",
		_environment_value, _platform_all,
		"Invert the gyroscope's left and right. With true, turning the\n"
		"controller right looks left. The stick's invert is separate." },
	{ "input.gyro_invert_vertical", _config_boolean, "false", "HALO_GYRO_INVERT_VERTICAL",
		_environment_value, _platform_all,
		"Invert the gyroscope's up and down. With true, tilting the controller\n"
		"up looks down. The stick's invert is separate." },
#ifdef HALO_PORT_GYRO_SDL
	{ "input.gyro_horizontal_axis", _config_string, "\"yaw\"", "HALO_GYRO_HORIZONTAL_AXIS", _environment_value,
		_platform_all,
		"What turns the view left and right: \"yaw\", turning the controller,\n"
		"or \"roll\", tilting it like a steering wheel." },
	{ "input.gyro_deadzone", _config_real, "0.75", "HALO_GYRO_DEADZONE", _environment_value, _platform_all,
		"Gyroscope motion slower than this many degrees a second does not\n"
		"turn the view. From 0 to 10." },
#endif
#endif
	{ "input.left_stick_dead_zone", _config_integer, "-1", "HALO_LEFT_STICK_DEAD_ZONE", _environment_value, _platform_all,
		"How far the controller's left stick moves before it moves the player,\n"
		"in percent of its travel (0 to 50): lower for finer control, higher for\n"
		"a worn stick that drifts; -1 for the game's own (27%). On Android, the\n"
		"touch controls' stick too." },
	{ "input.right_stick_dead_zone", _config_integer, "-1", "HALO_RIGHT_STICK_DEAD_ZONE", _environment_value, _platform_all,
		"How far the controller's right stick moves before it turns the view, in\n"
		"percent of its travel (0 to 50); -1 for the game's own (27%)." },

	{ "input.auto_button_detection", _config_boolean, "true", "HALO_AUTO_BUTTON_DETECTION", _environment_value, _platform_all,
		"Limit Button Style to the assigned controller's family. Unknown devices\n"
		"keep the manual choice. Device detection itself is always available." },
	{ "input.controller_p1", _config_string, "\"\"", "HALO_CONTROLLER_P1", _environment_value, _platform_all,
		"P1 custom controller layout; empty uses the profile. Edit in Gamepads >\n"
		"Button Remapping. v2: stores 25 physical-button names, including unbound.\n"
		"Gameplay and debug camera have separate bindings. Old ten-action layouts\n"
		"are accepted. See docs/reading/controller_remapping.md for the full order." },
	{ "input.controller_p2", _config_string, "\"\"", "HALO_CONTROLLER_P2", _environment_value, _platform_all,
		"P2 custom controller buttons, same format as controller_p1. Empty uses the profile." },
	{ "input.controller_p3", _config_string, "\"\"", "HALO_CONTROLLER_P3", _environment_value, _platform_all,
		"P3 custom controller buttons, same format as controller_p1. Empty uses the profile." },
	{ "input.controller_p4", _config_string, "\"\"", "HALO_CONTROLLER_P4", _environment_value, _platform_all,
		"P4 custom controller buttons, same format as controller_p1. Empty uses the profile." },
	/* ---- controls: the keyboard and mouse's own (port/linux/src/xinput_sdl.c) */
	{ "controls.move_forward", _config_string, "\"W\"", "HALO_KEY_MOVE_FORWARD", _environment_value, _platform_all,
		"Move forward." },
	{ "controls.move_backward", _config_string, "\"S\"", "HALO_KEY_MOVE_BACKWARD", _environment_value, _platform_all,
		"Move backward." },
	{ "controls.strafe_left", _config_string, "\"A\"", "HALO_KEY_STRAFE_LEFT", _environment_value, _platform_all,
		"Move left." },
	{ "controls.strafe_right", _config_string, "\"D\"", "HALO_KEY_STRAFE_RIGHT", _environment_value, _platform_all,
		"Move right." },
#ifndef HALO_CONSOLE_NO_FORGE
	/* ---- Forge's monitor's keys (port/linux/game/forge.c, halo_keyboard.h's
	halo_forge_key): only Forge reads them, and only while its player is the
	monitor, so they may share the actions' keys */
	{ "controls.forge_up", _config_string, "\"Space\"", "HALO_KEY_FORGE_UP", _environment_value, _platform_desktop,
		"Forge's monitor: fly up." },
	{ "controls.forge_down", _config_string, "\"Left Ctrl, C\"", "HALO_KEY_FORGE_DOWN", _environment_value, _platform_desktop,
		"Forge's monitor: fly down." },
	{ "controls.forge_fast", _config_string, "\"Left Shift\"", "HALO_KEY_FORGE_FAST", _environment_value, _platform_desktop,
		"Forge's monitor: fly four times as fast while held." },
	{ "controls.forge_grab", _config_string, "\"Mouse Left\"", "HALO_KEY_FORGE_GRAB", _environment_value, _platform_desktop,
		"Forge's monitor: grab what the crosshair is on, and let go of what is\nheld." },
	{ "controls.forge_rotate", _config_string, "\"Mouse Right\"", "HALO_KEY_FORGE_ROTATE", _environment_value, _platform_desktop,
		"Forge's monitor: while held with something held, the mouse turns it\n(rotate mode)." },
	{ "controls.forge_nearer", _config_string, "\"Wheel Down\"", "HALO_KEY_FORGE_NEARER", _environment_value, _platform_desktop,
		"Forge's monitor: what is held comes nearer." },
	{ "controls.forge_farther", _config_string, "\"Wheel Up\"", "HALO_KEY_FORGE_FARTHER", _environment_value, _platform_desktop,
		"Forge's monitor: what is held goes farther away." },
	{ "controls.forge_copy", _config_string, "\"F\"", "HALO_KEY_FORGE_COPY", _environment_value, _platform_desktop,
		"Forge's monitor: a copy of what is held or aimed at, held." },
	{ "controls.forge_delete", _config_string, "\"Delete, X\"", "HALO_KEY_FORGE_DELETE", _environment_value, _platform_desktop,
		"Forge's monitor: delete what is held or aimed at." },
	{ "controls.forge_upright", _config_string, "\"U\"", "HALO_KEY_FORGE_UPRIGHT", _environment_value, _platform_desktop,
		"Forge's monitor: set what is held or aimed at upright." },
	{ "controls.forge_speed", _config_string, "\"Q\"", "HALO_KEY_FORGE_SPEED", _environment_value, _platform_desktop,
		"Forge's monitor: the next flying speed; in rotate mode, the next\nrotation snap." },
	{ "controls.forge_nudge", _config_string, "\"N\"", "HALO_KEY_FORGE_NUDGE", _environment_value, _platform_desktop,
		"Forge's monitor: in rotate mode, nudge mode on or off." },
	{ "controls.forge_menu", _config_string, "\"E\"", "HALO_KEY_FORGE_MENU", _environment_value, _platform_desktop,
		"Forge's monitor: the Forge menu (objects, properties, layouts, options)." },
	{ "controls.forge_monitor", _config_string, "\"M\"", "HALO_KEY_FORGE_MONITOR", _environment_value, _platform_desktop,
		"Forge: switch between the monitor and playing." },
#endif

	{ "controls.jump", _config_string, "\"Space\"", "HALO_KEY_JUMP", _environment_value, _platform_all,
		"Jump. It also skips cutscenes." },
#ifdef HALO_BROWSER
	/* (in a browser, Ctrl makes Ctrl+W and the like a slip of the finger
	away from closing the tab) */
	{ "controls.crouch", _config_string, "\"C\"", "HALO_KEY_CROUCH", _environment_value, _platform_all,
		"Crouch." },
#else
	{ "controls.crouch", _config_string, CROUCH_KEYS, "HALO_KEY_CROUCH", _environment_value, _platform_all,
		"Crouch." },
#endif
	{ "controls.fire", _config_string, "\"Mouse Left\"", "HALO_KEY_FIRE", _environment_value, _platform_all,
		"Fire." },
	{ "controls.throw_grenade", _config_string, "\"Mouse Right, G\"", "HALO_KEY_THROW_GRENADE", _environment_value,
		_platform_all,
		"Throw a grenade." },
	{ "controls.use_equipment", _config_string, "\"J\"", "HALO_KEY_USE_EQUIPMENT", _environment_value, _platform_all,
		"Activate a carried Extraction power-up. Rebind in Controls Setup." },
	{ "controls.melee", _config_string, "\"F, Mouse 4\"", "HALO_KEY_MELEE", _environment_value, _platform_all,
		"Melee attack." },
	{ "controls.reload", _config_string, "\"R\"", "HALO_KEY_RELOAD", _environment_value, _platform_all,
		"Reload." },
	{ "controls.zoom", _config_string, "\"Z, Mouse Middle\"", "HALO_KEY_ZOOM", _environment_value, _platform_all,
		"Zoom." },
	{ "controls.switch_weapon", _config_string, "\"Wheel, 1\"", "HALO_KEY_SWITCH_WEAPON", _environment_value,
		_platform_all,
		"Switch weapons." },
	{ "controls.switch_grenade", _config_string, "\"X\"", "HALO_KEY_SWITCH_GRENADE", _environment_value, _platform_all,
		"Switch grenades." },
	{ "controls.action", _config_string, "\"E\"", "HALO_KEY_ACTION", _environment_value, _platform_all,
		"Action: pick up and swap weapons, get in and out of vehicles, and\n"
		"press switches." },
	{ "controls.flashlight", _config_string, "\"Q\"", "HALO_KEY_FLASHLIGHT", _environment_value, _platform_all,
		"Flashlight." },
	{ "controls.scoreboard", _config_string, "\"Tab\"", "HALO_KEY_SCOREBOARD", _environment_value, _platform_all,
		"Show the scores." },
	{ "controls.pause", _config_string, "\"Escape\"", "HALO_KEY_PAUSE", _environment_value, _platform_all,
		"Open the pause menu." },
	{ "controls.screenshot", _config_string, "\"F10\"", "HALO_KEY_SCREENSHOT", _environment_value, _platform_all,
		"Save a PNG screenshot beside maps/ (press once per capture)." },
	{ "controls.toggle_hud", _config_string, "\"Backquote\"", "HALO_KEY_TOGGLE_HUD", _environment_value, _platform_all,
		"Toggle the gameplay HUD while keeping the first-person weapon visible." },
	{ "controls.vehicle_secondary_fire", _config_string, "\"\"", "HALO_KEY_VEHICLE_SECONDARY_FIRE", _environment_value,
		_platform_all,
		"A vehicle's secondary fire. Empty uses the grenade key, as before." },
	{ "controls.walk", _config_string, "\"\"", "HALO_KEY_WALK", _environment_value, _platform_all,
		"Walk while held: half speed, as a stick pushed halfway. Empty is\n"
		"none, as before." },
#ifdef HALO_HALO2
	/* ---- Halo 2 mode's own button layout (port/common/input/host/controller_layout.c, as
	Halo: The Master Chief Collection keeps each game's; Halo 3 mode keeps its
	own in its profile) */
	{ "controls_halo2.button_layout", _config_string, "\"\"", "HALO_H2_BUTTON_LAYOUT", _environment_value,
		_platform_desktop | _platform_unlisted,
		"Halo 2's button layout, by its name (\"Boxer\"), from Halo 2's BUTTONS\n"
		"screen. Empty: Default. Halo's own is its profile's, apart from this." },
	{ "controls_halo2.dual_wield", _config_string, "\"Left Shift\"", "HALO_H2_KEY_DUAL_WIELD", _environment_value,
		_platform_desktop,
		"Halo 2's left hand: hold it over a weapon to pick it up as a second\n"
		"weapon, press it to drop the second weapon." },
	{ "controls_halo2.fire_left", _config_string, "\"\"", "HALO_H2_KEY_FIRE_LEFT", _environment_value,
		_platform_desktop,
		"Halo 2's second weapon's fire. Empty uses the grenade key." },
	{ "controls_halo2.reload_left", _config_string, "\"\"", "HALO_H2_KEY_RELOAD_LEFT", _environment_value,
		_platform_desktop,
		"Reload Halo 2's second weapon alone. With a key here, the reload key\n"
		"reloads the right weapon alone. Empty: the reload key reloads both." },
	{ "controls_halo3.dual_wield", _config_string, "\"Left Shift\"", "HALO_H3_KEY_DUAL_WIELD", _environment_value,
		_platform_desktop,
		"Halo 3's left hand: hold it over a weapon to pick it up as a second\n"
		"weapon, press it to drop the second weapon." },
	{ "controls_halo3.fire_left", _config_string, "\"\"", "HALO_H3_KEY_FIRE_LEFT", _environment_value,
		_platform_desktop,
		"Halo 3's second weapon's fire. Empty uses the grenade key." },
	{ "controls_halo3.reload_left", _config_string, "\"\"", "HALO_H3_KEY_RELOAD_LEFT", _environment_value,
		_platform_desktop,
		"Reload Halo 3's second weapon alone. With a key here, the reload key\n"
		"reloads the right weapon alone. Empty: the reload key reloads both." },
	{ "controls_halo3.equipment", _config_string, "\"\"", "HALO_H3_KEY_EQUIPMENT", _environment_value,
		_platform_desktop,
		"Use Halo 3's equipment. The flashlight key uses it too." },
#ifndef HALO_CONSOLE_NO_CONTROLS
	/* ---- each game's own keys for [controls]' actions: empty (the default)
	follows [controls], "None" is no key in that game (config_game_binding) */
#define CONTROLS_GAME_KEY(name, variable) \
	{ "controls_halo2." name, _config_string, "\"\"", "HALO_H2_KEY_" variable, _environment_value, \
		_platform_desktop | _platform_unlisted, \
		"Halo 2's own keys for this control. Empty uses [controls]'. \"None\" is no key." }, \
	{ "controls_halo3." name, _config_string, "\"\"", "HALO_H3_KEY_" variable, _environment_value, \
		_platform_desktop | _platform_unlisted, \
		"Halo 3's own keys for this control. Empty uses [controls]'. \"None\" is no key." },
	CONTROLS_GAME_KEY("move_forward", "MOVE_FORWARD")
	CONTROLS_GAME_KEY("move_backward", "MOVE_BACKWARD")
	CONTROLS_GAME_KEY("strafe_left", "STRAFE_LEFT")
	CONTROLS_GAME_KEY("strafe_right", "STRAFE_RIGHT")
	CONTROLS_GAME_KEY("jump", "JUMP")
	CONTROLS_GAME_KEY("crouch", "CROUCH")
	CONTROLS_GAME_KEY("fire", "FIRE")
	CONTROLS_GAME_KEY("throw_grenade", "THROW_GRENADE")
	CONTROLS_GAME_KEY("melee", "MELEE")
	CONTROLS_GAME_KEY("reload", "RELOAD")
	CONTROLS_GAME_KEY("zoom", "ZOOM")
	CONTROLS_GAME_KEY("switch_weapon", "SWITCH_WEAPON")
	CONTROLS_GAME_KEY("switch_grenade", "SWITCH_GRENADE")
	CONTROLS_GAME_KEY("action", "ACTION")
	CONTROLS_GAME_KEY("flashlight", "FLASHLIGHT")
	CONTROLS_GAME_KEY("scoreboard", "SCOREBOARD")
	CONTROLS_GAME_KEY("pause", "PAUSE")
	CONTROLS_GAME_KEY("chat_all", "CHAT_ALL")
	CONTROLS_GAME_KEY("chat_team", "CHAT_TEAM")
	CONTROLS_GAME_KEY("chat_log", "CHAT_LOG")
	CONTROLS_GAME_KEY("push_to_talk", "PUSH_TO_TALK")
	CONTROLS_GAME_KEY("voice_channel", "VOICE_CHANNEL")
	CONTROLS_GAME_KEY("vehicle_secondary_fire", "VEHICLE_SECONDARY_FIRE")
	CONTROLS_GAME_KEY("walk", "WALK")
#undef CONTROLS_GAME_KEY
#endif
#endif
	{ "controls.inspect", _config_string, "\"I\"", "HALO_KEY_INSPECT", _environment_value, _platform_all,
		"Inspect a held weapon with its first-person pose animation when available.\n"
		"Press again to restart. Fire, reload, switch weapons or zoom to cancel." },
	{ "controls.teammate_names", _config_string, "\"Alt+H\"", "HALO_KEY_TEAMMATE_NAMES", _environment_value, _platform_all,
		"Hide or show teammate names above their heads for this session.\n"
		"Player Names and the host's rules still determine which names can appear." },
	{ "controls.third_person", _config_string, "\"Alt+V\"", "HALO_KEY_THIRD_PERSON", _environment_value, _platform_all,
		"Switch between first and third person on foot for this session." },
	{ "controls.free_camera", _config_string, "\"Alt+M\"", "HALO_KEY_FREE_CAMERA", _environment_value, _platform_all,
		"Toggle the free camera." },
	{ "controls.theater_controls", _config_string, "\"Alt+T\"", "HALO_KEY_THEATER_CONTROLS", _environment_value, _platform_all,
		"Show or hide the controls while reviewing a recording." },
	{ "controls.push_to_talk", _config_string, "\"V\"", "HALO_KEY_PUSH_TO_TALK", _environment_value, _platform_all,
		"Voice chat: talk while it is held (audio.voice_chat \"push_to_talk\")." },
	{ "controls.chat_all", _config_string, "\"T\"", "HALO_KEY_CHAT_ALL", _environment_value, _platform_all,
		"Chat to everyone." },
	{ "controls.chat_team", _config_string, "\"Y\"", "HALO_KEY_CHAT_TEAM", _environment_value, _platform_all,
		"Chat to your team." },
	{ "controls.chat_log", _config_string, "\"H\"", "HALO_KEY_CHAT_LOG", _environment_value, _platform_all,
		"Chat history and the player list. M mutes a player there." },
	{ "controls.chat", _config_string, "\"\"", "HALO_KEY_CHAT", _environment_value, _platform_all,
		"OpenCE's text chat: type a line to everyone (Enter sends it, Escape lets\n"
		"it go). None by default: controls.chat_all is the game's chat, which\n"
		"OpenCE players' lines reach." },
	{ "controls.team_chat", _config_string, "\"\"", "HALO_KEY_TEAM_CHAT", _environment_value, _platform_all,
		"OpenCE's text chat: type a line to your team. None by default\n"
		"(controls.chat_team)." },
	{ "controls.vote_yes", _config_string, "\"F1\"", "HALO_KEY_VOTE_YES", _environment_value, _platform_all,
		"Network games' votes (to kick a player, to end the game): vote yes in\n"
		"the vote running, whose box shows at the left." },
	{ "controls.vote_no", _config_string, "\"F2\"", "HALO_KEY_VOTE_NO", _environment_value, _platform_all,
		"Network games' votes: vote no in the vote running." },
	/* (ChupathingyCE's voice chat's, not built in this fork: halo_port_features.h) */
	{ "controls.voice_channel", _config_string, "\"B\"", "HALO_KEY_VOICE_CHANNEL", _environment_value, _platform_all,
		"Switch the voice channel you talk on: party, team, proximity.\n"
		"On a controller, press the D-pad left." },
#ifndef HALO_CONSOLE_NO_CONTROLS
	{ "controls.controller_layout", _config_string, "\"\"", "HALO_CONTROLLER_LAYOUT", _environment_value,
		_platform_all,
		"The Custom controller layout from the Controls screen. It is a list of\n"
		"action and button pairs separated by commas, like \"jump=B,melee=RB\".\n"
		"Leave it empty for the default." },
#endif

#ifdef HALO_GUIDE
	/* ---- DELTA (port/linux/game/guide.c); an older version's guide.* and
	controls.guide names go on under these (config_renamed) */
#ifdef __APPLE__
	/* (a Mac keeps F3 for Mission Control and the F keys for itself unless
	fn is held: the backslash key too, which nothing else takes) */
	{ "controls.delta", _config_string, "\"F3, Backslash\"", "HALO_KEY_DELTA", _environment_value, _platform_all,
		"The keys that open and close the Delta Guide, separated by commas: F3\n"
		"to F8, or another key the game doesn't use. A Mac takes F3 for Mission\n"
		"Control unless fn is held, so the backslash key (Backslash) opens it\n"
		"too." },
#else
	{ "controls.delta", _config_string, "\"F3\"", "HALO_KEY_DELTA", _environment_value, _platform_all,
		"The keys that open and close the Delta Guide, separated by commas: F3\n"
		"to F8, or another key the game doesn't use." },
#endif
	{ "controls.delta_button", _config_boolean, "true", "HALO_DELTA_BUTTON", _environment_value, _platform_all,
		"Open the Delta Guide with the controller's Guide button, where\n"
		"Fractum Halo can read it (Steam and the Xbox Game Bar may keep it for\n"
		"themselves)." },
#ifdef HALO_HALO2
	{ "delta.confirm_button", _config_string, "\"bottom\"", "HALO_DELTA_CONFIRM_BUTTON", _environment_value,
		_platform_all,
		"The button that picks in the Delta Guide: \"bottom\", the Xbox's A,\n"
		"or \"right\", as Nintendo's pads have it (the bottom one goes back).\n"
		"The game's own menus keep the Xbox's." },
	{ "delta.rumble", _config_boolean, "false", "HALO_DELTA_RUMBLE", _environment_value, _platform_all,
		"A short buzz on the controller when a press in the Delta Guide can do\n"
		"nothing there. Off by default, as the game's own menus have none." },
#endif
	{ "delta.hold_back", _config_boolean, "false", "HALO_DELTA_HOLD_BACK", _environment_value, _platform_all,
		"Open the Delta Guide by holding Back for about half a second in the\n"
		"menus. While on, the menus get a Back tap once it is let go, never a\n"
		"hold. Off by default: the Xbox's Back acts on press." },
	{ "delta.pause_menu", _config_boolean, "true", "HALO_DELTA_PAUSE_MENU", _environment_value, _platform_all,
		"Put the Delta Guide in the pause menu, in every menu set." },
#ifdef HALO_ANDROID
	/* (a touch screen has no Guide button, and its controls hide in the
	menus: the rows are the way in there) */
	{ "delta.menu_item", _config_boolean, "true", "HALO_DELTA_MENU_ITEM", _environment_value, _platform_all,
		"Put the Delta Guide on the main menu and the Multiplayer menu, in\n"
		"every menu set. On by default on Android, where a touch screen has no\n"
		"Guide button. Takes effect the next time the menus load." },
#else
	{ "delta.menu_item", _config_boolean, "false", "HALO_DELTA_MENU_ITEM", _environment_value, _platform_all,
		"Put the Delta Guide on the main menu and the Multiplayer menu, in\n"
		"every menu set. Off by default: a note on the main menu says how to\n"
		"open it. Takes effect the next time the menus load." },
#endif
	{ "delta.hint_shown", _config_integer, "0", "HALO_DELTA_HINT_SHOWN", _environment_value, _platform_all,
		"How many times the main menu has said how to open the Delta Guide\n"
		"(it says so three times, then no more)." },
	{ "delta.guide_background", _config_string, "\"auto\"", "HALO_DELTA_GUIDE_BACKGROUND", _environment_value,
		_platform_all,
		"What the Delta Guide draws behind its panel: \"plain\" (a dark\n"
		"shade over the game), \"cellwall\" (the Xbox dashboard's cell wall,\n"
		"in the theme's colors) or \"auto\" (the cell wall with Dashboard\n"
		"Green, the shade with the others). A change shows at once." },
	{ "delta.notify_in_game", _config_boolean, "false", "HALO_DELTA_NOTIFY_IN_GAME", _environment_value,
		_platform_all,
		"Show the Delta Guide's notifications during a game. They always show\n"
		"in the menus." },
	{ "delta.notify_online", _config_boolean, "false", "HALO_DELTA_NOTIFY_ONLINE", _environment_value,
		_platform_all,
		"Show a notification in the menus when a friend comes online." },
	{ "delta.bring_party", _config_boolean, "true", "HALO_DELTA_BRING_PARTY", _environment_value,
		_platform_all,
		"When you lead a party, it follows you into the games you join or\n"
		"host." },
	{ "delta.follow_leader", _config_string, "\"ask\"", "HALO_DELTA_FOLLOW_LEADER", _environment_value,
		_platform_all,
		"When you're in a party and its leader goes to a game: \"ask\" (a few\n"
		"seconds to stay, then you follow; in a game you stay unless you press\n"
		"join), \"always\" (you follow when the seconds run out, in a game\n"
		"too) or \"never\"." },
#endif
#ifdef HALO_CAPTURE
	/* ---- clips (capture.c; port, this fork: not built, HALO_CAPTURE. Its keys,
	controls.screenshot, controls.capture_buttons and controls.clip, are left
	out: the first is the fork's, OpenCE's, in the controls above) */
	{ "clips.enabled", _config_boolean, "false", "HALO_CLIPS", _environment_value, _platform_desktop,
		"Keep the last clips.seconds of the game in memory, so that\n"
		"controls.clip can save them as a video. Read when Chupathingy starts." },
	{ "clips.seconds", _config_integer, "30", "HALO_CLIPS_SECONDS", _environment_value, _platform_desktop,
		"How many seconds a clip keeps, from 5 to 120. Read when Chupathingy\n"
		"starts." },
#endif

	/* ---- chat */
	{ "chat.enabled", _config_boolean, "true", "HALO_CHAT", _environment_value, _platform_all | _platform_xbox,
		"Text chat with Chupathingy players. T talks to everyone, and Y to your\n"
		"team." },
	{ "chat.show", _config_string, "\"all\"", "HALO_CHAT_SHOW", _environment_value, _platform_all | _platform_xbox,
		"Whose chat lines you see: \"all\", \"team\" or \"off\"." },
	{ "chat.filter", _config_string, "\"mask\"", "HALO_CHAT_FILTER", _environment_value, _platform_all | _platform_xbox,
		"What happens to blocked words in chat. \"mask\" stars them out. \"hide\"\n"
		"hides the line. \"show\" shows it." },
	{ "chat.filter_file", _config_string, "\"chat_filter.txt\"", "HALO_CHAT_FILTER_FILE", _environment_value,
		_platform_all,
		"A file of your own blocked words in the save folder, one per line.\n"
		"Write \"whole <word>\" to block only the whole word. Lines that start\n"
		"with # are comments." },
	{ "chat.streamer_mode", _config_boolean, "false", "HALO_CHAT_STREAMER_MODE", _environment_value, _platform_all | _platform_xbox,
		"Show other players in chat by their team's name. Blocked words are\n"
		"always starred out." },
	{ "chat.quick_messages", _config_string,
		"\"Nice shot|Need backup|On my way|Thanks|Good game|Sorry\"", "HALO_CHAT_QUICK_MESSAGES",
		_environment_value, _platform_all | _platform_xbox,
		"Quick messages for the controller, separated by |. D-pad up picks one,\n"
		"and D-pad down sends it. Leave it empty for none." },

	/* ---- campaign */
	{ "campaign.bigger_battles", _config_string, "\"off\"", "HALO_BIGGER_BATTLES", _environment_value, _platform_desktop,
		"Local Halo CE campaign enemy squads: off, 2x or 3x. Legendary halves extras, rounded up. Saved per level." },

	/* ---- game */
#ifndef HALO_CONSOLE_NO_FORGE
	{ "game.forge", _config_boolean, DEFAULT_FORGE, "HALO_FORGE", _environment_value, _platform_all,
		"Forge, the layout editor of the multiplayer maps and the campaign\n"
		"missions (their AI characters): FORGE in the Multiplayer menu, and the\n"
		"console's forge commands. Local games only. On by default on the\n"
		"computers. FORGE in the Delta Guide's SETTINGS. See docs/forge.md." },
#ifdef HALO_HALO2
	{ "game.forge_halo2", _config_boolean, "false", "HALO_FORGE_HALO2", _environment_value, _platform_all,
		"Halo 2 mode only: Forge on Halo 2's multiplayer maps, the console's\n"
		"forge commands for now. Halo 2 had no Forge. Off by default. See\n"
		"docs/forge.md." },
#endif
	/* (forge.h FORGE_BUILD_MAXIMUM_OBJECTS and _AI: a build with the console's
	tables keeps the console's numbers) */
#ifdef HALO_CONSOLE_LIMITS
	{ "game.forge_objects", _config_integer, "256", "HALO_FORGE_OBJECTS", _environment_value, _platform_all,
		"Forge: the most objects and markers a layout holds (64 to 256 on this\n"
		"build). A layout of more places what fits. See docs/forge.md." },
	{ "game.forge_ai", _config_integer, "32", "HALO_FORGE_AI", _environment_value, _platform_all,
		"Forge: the most AI characters alive at once (8 to 32 on this build).\n"
		"Past it, the rest wait for room. See docs/forge.md." },
#else
	{ "game.forge_objects", _config_integer, "512", "HALO_FORGE_OBJECTS", _environment_value, _platform_all,
		"Forge: the most objects and markers a layout holds (64 to 512). A\n"
		"layout of more places what fits. See docs/forge.md." },
	{ "game.forge_ai", _config_integer, "128", "HALO_FORGE_AI", _environment_value, _platform_all,
		"Forge: the most AI characters alive at once (8 to 128). Past it, the\n"
		"rest wait for room. See docs/forge.md." },
#endif
	{ "game.forge_hold_to_delete", _config_string, "\"off\"", "HALO_FORGE_HOLD_TO_DELETE", _environment_value,
		_platform_all,
		"How Forge's monitor deletes: \"off\" at a press of Y or the delete key,\n"
		"\"controller\" when the controller's Y is held half a second (the key\n"
		"still at a press), \"all\" when either is held. DELETE in the Forge\n"
		"menu's OPTIONS. See docs/forge.md." },
	{ "game.forge_grab_range", _config_string, "\"far\"", "HALO_FORGE_GRAB_RANGE", _environment_value,
		_platform_all,
		"How far Forge's crosshair reaches to grab, copy or delete: \"near\"\n"
		"(20 world units, about 60 m), \"medium\" (35 world units, about 105 m)\n"
		"or \"far\" (60 world units, about 180 m: the default). GRAB RANGE in the\n"
		"Forge menu's OPTIONS. See docs/forge.md." },
#ifdef HALO_HALO2
	{ "game.forge_hosted", _config_boolean, "false", "HALO_FORGE_HOSTED", _environment_value, _platform_all,
		"Halo 3 mode: a multiplayer game this machine hosts for others (a\n"
		"player hosting, or a dedicated server) is a Forge game of the map,\n"
		"and every machine that joins edits it with the host: what anyone\n"
		"places, moves or deletes is the host's, and everyone's. Off: hosted\n"
		"games play as ever. See docs/forge.md." },
	{ "game.forge_hosted_layout", _config_string, "\"\"", "HALO_FORGE_HOSTED_LAYOUT", _environment_value, _platform_all,
		"Halo 3 mode, with game.forge_hosted: the saved Forge layout (its file's\n"
		"name in the map's Forge folder) a hosted Forge game starts from, on a\n"
		"map it was saved on; every machine that joins gets it. Empty: the\n"
		"map (and its map variant) as it is. See docs/forge.md." },
	{ "game.forge_game_layout", _config_string, "\"\"", "HALO_FORGE_GAME_LAYOUT", _environment_value, _platform_all,
		"Halo 3 mode, with game.forge_hosted off: the saved Forge layout (its\n"
		"file's name in the map's Forge folder) a custom game you start or host\n"
		"for others is played on, on a map it was saved on. The host places it\n"
		"and every machine that joins gets it; nobody edits it. Empty, or a map\n"
		"with no such layout: the map as it is. See docs/forge.md." },
	{ "game.forge_halo3_menus", _config_boolean, "true", "HALO_FORGE_HALO3_MENUS", _environment_value, _platform_all,
		"Halo 3 mode: Forge on a Halo 3 map uses Halo 3's own Forge screens and\n"
		"HUD, read from the map (the object menu, the item properties, the\n"
		"budget, the FORGE pane, the monitor's hints with button pictures).\n"
		"Off: this engine's Forge panel, prompt bar and lines, as on other\n"
		"maps. See docs/forge.md." },
	{ "game.forge_camera_panning", _config_string, "\"hold\"", "HALO_FORGE_CAMERA_PANNING", _environment_value,
		_platform_all,
		"Halo 3 mode: Forge's monitor on a Halo 3 map flies level while the\n"
		"right stick is clicked: \"hold\" while it is held (Halo 3's default),\n"
		"\"toggle\" on and off at each click. CAMERA SETTINGS in the pause\n"
		"menu's SETTINGS in a Forge game. See docs/forge.md." },
	{ "game.forge_camera_speed", _config_string, "\"normal\"", "HALO_FORGE_CAMERA_SPEED", _environment_value,
		_platform_all,
		"Halo 3 mode: how fast Forge's monitor flies on a Halo 3 map, Halo 3's\n"
		"camera speeds: \"slow\", \"normal\", \"fast\" or \"very_fast\". CAMERA\n"
		"SETTINGS in the pause menu's SETTINGS in a Forge game." },
	{ "game.forge_camera_thrust", _config_string, "\"normal\"", "HALO_FORGE_CAMERA_THRUST", _environment_value,
		_platform_all,
		"Halo 3 mode: how much the left trigger speeds Forge's monitor on a\n"
		"Halo 3 map, Halo 3's camera thrusts: \"slow\", \"normal\" or \"fast\".\n"
		"CAMERA SETTINGS in the pause menu's SETTINGS in a Forge game." },
#endif
	{ "game.forge_multi_select", _config_boolean, "false", "HALO_FORGE_MULTI_SELECT", _environment_value, _platform_all,
		"Forge's multi-select (not in Halo 3: off keeps Forge as Halo 3's, one\n"
		"object at a time). On, the monitor holds Back with A (the object under\n"
		"the crosshair), X (its kind), Y (not its kind), RB (everything near\n"
		"it), B (the others instead) or LB (none) to select objects; taking,\n"
		"turning, copying or deleting one of them does all of them, one step\n"
		"for undo. See docs/forge.md." },
	{ "game.forge_magnets", _config_boolean, "false", "HALO_FORGE_MAGNETS", _environment_value, _platform_all,
		"Forge's magnets (not in Halo 3: off keeps Forge as Halo 3's). On, an\n"
		"object let go near another moves so that their closest snap points\n"
		"(the corners, edges' and faces' middles of each one's own collision\n"
		"box) meet, blocks edge to edge. See docs/forge.md." },
	{ "game.forge_magnets_shown", _config_boolean, "true", "HALO_FORGE_MAGNETS_SHOWN", _environment_value, _platform_all,
		"With game.forge_magnets on: the pair of points that would meet is\n"
		"marked while an object is held." },
	{ "game.forge_magnet_strength", _config_string, "\"medium\"", "HALO_FORGE_MAGNET_STRENGTH", _environment_value,
		_platform_all,
		"With game.forge_magnets on: how close two points must be to meet:\n"
		"\"weak\" (0.2 world units), \"medium\" (0.4) or \"strong\" (0.8)." },
	{ "game.forge_full_list", _config_boolean, "false", "HALO_FORGE_FULL_LIST", _environment_value, _platform_all,
		"Forge's full object list: the Forge menu lists every object the map's\n"
		"tags have (DEVICES and BIPEDS too), and OTHER MAPS brings objects in\n"
		"from the other maps in your maps folder (a Banshee on Blood Gulch).\n"
		"FULL OBJECT LIST in the Forge menu's OPTIONS. See docs/forge.md." },
	{ "game.forge_held_facing", _config_string, "\"keep\"", "HALO_FORGE_HELD_FACING", _environment_value,
		_platform_all,
		"What Forge's monitor holds: \"keep\" keeps the facing it was grabbed\n"
		"with (the default); \"view\" turns it with the camera until you turn it\n"
		"by hand. HELD FACING in the Forge menu's OPTIONS. See docs/forge.md." },
#endif
	{ "game.revive", _config_boolean, "false", "HALO_REVIVE", _environment_value, _platform_desktop,
		"Optional native Spartan emergency stabilization. First noncatastrophic\n"
		"lethal injury to a live on-foot body may incapacitate it instead of\n"
		"killing it. Hold Action within reach of an ally to apply biofoam;\n"
		"combat, walls, range, release or death interrupt. Real deaths cannot\n"
		"be medically revived. Default off; fixed at map start. Network play\n"
		"requires negotiated Forerunner medical co-op support in the room.\n"
		"Native physics and death/loot remain owners. Matching co-op checkpoints keep\n"
		"spent revivals. Restored critical bodies die. Restart saved operations.\n"
		"Bounded native revival is checked; hardware and full operations\n"
		"gameplay acceptance remain unverified." },
	{ "game.revive_seconds", _config_integer, "5", "HALO_REVIVE_SECONDS", _environment_value, _platform_desktop,
		"Held biofoam treatment seconds, 1 to 30; fixed at map start." },
	{ "game.revive_bleed_seconds", _config_integer, "30", "HALO_REVIVE_BLEED_SECONDS", _environment_value, _platform_desktop,
		"Incapacitation seconds before actual native death, 5 to 180; fixed at map start." },
	{ "game.vehicle_emp", _config_boolean, "false", "HALO_VEHICLE_EMP", _environment_value, _platform_desktop,
		"Local CE campaign only. EMP damage to a vehicle or rider cuts drive power for four seconds. Mounted guns still work." },
#ifdef _WIN64
	{ "game.h2_spartan_motion", _config_boolean, "false", "HALO_H2_SPARTAN_MOTION", _environment_value, _platform_windows,
		"Use the MCC Halo 2 Lockout Spartan jump and slope response in local CE games. Takes effect next map. Requires Halo 2 installed." },
#endif
	{ "game.vehicle_hijack", _config_boolean, "false", "HALO_VEHICLE_HIJACK", _environment_value, _platform_desktop,
		"Local CE campaign only. Hold Action beside a hostile driver or Warthog gunner to board. Melee the tank hatch or jump off." },
	{ "game.ragdolls", _config_boolean, "false", "HALO_RAGDOLLS", _environment_value, _platform_desktop,
		"Show physics-driven deaths for players and AI. Off uses classic death animations.\n"
		"This is a local visual setting for campaign, co-op, and multiplayer." },
	{ "game.extraction", _config_boolean, "false", "HALO_EXTRACTION", _environment_value, _platform_desktop,
		"Explicit editor launch or co-op option for an authored Extraction map.\n"
		"Ordinary solo Campaign ignores this setting. Requires a solo map\n"
		"with extraction_deploy/extraction_activate controls, extraction_zone\n"
		"and extraction_return. No raid timer; activate a ten-second signal\n"
		"then physically return alive to bank owned weapons/ammo and redeploy.\n"
		"Optional extraction_loadout control cycles compatible stashed weapons.\n"
		"All native player starts must be inside the safe hub. Dead/late players\n"
		"respawn there without world rewind. Deployed gear is lost on death or\n"
		"disconnect; saved escape settlement recovers after interruption.\n"
		"Local saved profiles and verified co-op identities own separate gear.\n"
		"Disable the built-in Firefight director; native AI scripts may run.\n"
		"Rarity/upgrades and the full hub UI remain unfinished." },
	{ "game.shared_gear", _config_boolean, "false", "HALO_SHARED_GEAR", _environment_value, _platform_desktop,
		"Allow compatible stored weapons to deploy across Extraction/Survival\n"
		"maps or a rebuilt cache. Uses the current map's loaded weapon paths\n"
		"and behavior; exact ammunition/battery values must fit its native\n"
		"definitions. Missing tags, objective weapons and incompatible gear\n"
		"stay in the stash. No tag imports or save conversion. Host-owned;\n"
		"default off preserves exact-cache choices. Gameplay unverified." },
	{ "game.start_map", _config_string, "\"\"", "HALO_START_MAP", _environment_value, _platform_desktop,
		"Once the main menu is ready, start this installed CE solo map fresh,\n"
		"for example 'gs_firefight@ce', using the current difficulty and a\n"
		"player profile. Empty keeps normal startup. Missing maps or resources\n"
		"leave the menus available. With no profile, create one there and the\n"
		"requested map starts afterwards. This does not host\n"
		"a network game or import Firefight JSON. Use private saves for playtests." },
	{ "game.start_with_one_player", _config_boolean, DEFAULT_START_ALONE, "HALO_START_WITH_ONE_PLAYER", _environment_value,
		_platform_all | _platform_xbox,
		"Let a game you host start with only you. Others can join while it\n"
		"is on. false waits for a second player, as on the Xbox.\n"
		"Competitive network matches still need both teams once a second player joins." },
	{ "game.unlock_all_levels", _config_boolean, "false", "HALO_UNLOCK_ALL_LEVELS", _environment_value, _platform_all | _platform_xbox,
		"New profiles start with every campaign level unlocked." },
	{ "game.language", _config_string, "\"\"", "HALO_LANGUAGE", _environment_value, _platform_all,
		"The game's language: \"ja\", \"de\", \"fr\", \"es\" or \"it\". Leave it\n"
		"empty for English." },
	{ "game.enhanced_animations", _config_boolean, "true", "HALO_ENHANCED_ANIMATIONS", _environment_value, _platform_all,
		"The player bipeds' grenade throws keep their legs moving (crouched,\n"
		"in the air and in a vehicle's seat too), riders' hands leave the grips\n"
		"to throw and reload, and a player turns with the aim while throwing\n"
		"and in the air (so shots after a turn in a jump go to the crosshair);\n"
		"false: the original animations, which freeze the legs and stand a\n"
		"rider up (the turning, which moves where shots go, stays on in a\n"
		"network game for every player)." },
	{ "game.console_log", _config_string, "\"none\"", "HALO_CONSOLE_LOG", _environment_value, _platform_all | _platform_xbox,
		"What the console shows on screen: \"important\", \"all\" or \"none\".\n"
		"debug.txt always has every line." },
	{ "game.mods", _config_boolean, "true", "HALO_MODS", _environment_value, _platform_all,
		"Play the mods in the mods folder beside maps: Halo Editing Kit tag files\n"
		"(sounds for now) over a map's own, as a resource pack. Nothing happens\n"
		"while the folder is empty. Local games only: a network game plays the\n"
		"map's own tags. See docs/mods.md." },
	{ "game.pack_menus", _config_string, "\"\"", "HALO_PACK_MENUS", _environment_value, _platform_all | _platform_xbox,
		"Play with a map pack's own menus, named by the pack's folder. \"cex\"\n"
		"uses maps_cex/ui.map, the menus of Halo CE+. Leave it empty for the\n"
		"game's own menus. Restart Fractum Halo after a change." },
	{ "game.downloaded_maps", _config_string, "\"\"", "HALO_DOWNLOADED_MAPS", _environment_value,
		_platform_all | _platform_server,
		"Maps also treated as downloaded (a map the game downloads is marked so\n"
		"by itself), separated by commas (bloodgulch, hugeass@ce), or \"*\" for\n"
		"all. Their scripts can't change your settings or other players' games." },
	{ "game.move_old_map_folders", _config_string, "\"ask\"", "HALO_MOVE_OLD_MAP_FOLDERS", _environment_value,
		_platform_all,
		"Move maps from the old maps/ce and md_maps folders to maps_ce, maps_md\n"
		"and maps_pc: \"ask\", \"yes\" or \"no\"." },
	{ "game.custom_edition", _config_boolean, "true", "HALO_CUSTOM_EDITION", _environment_value, _platform_all,
		"Play Halo PC maps (not those that need OpenSauce): Custom Edition's in\n"
		"maps_ce (with Custom Edition's bitmaps.map, sounds.map and loc.map),\n"
		"OpenCE's custom_maps or paths.custom_edition, HaloMD's in maps_md and\n"
		"Halo PC's in maps_pc. Their tags are checked as the game's own maps'\n"
		"are before they run. false: none of them is listed, played or\n"
		"downloaded (OpenCE's setting)." },
#if HALO_MCC
	{ "game.mcc_campaigns", _config_boolean, "true", "HALO_MCC_CAMPAIGNS", _environment_value, _platform_all,
		"Use explicit MCC campaign manifests for mission discovery, ordering and\n"
		"progression. Reopen the map list after changing this." },
	{ "game.workshop_maps", _config_boolean, "true", "HALO_WORKSHOP_MAPS", _environment_value, _platform_desktop,
		"Discover installed Halo CE Steam Workshop maps. Read-only desktop\n"
		"discovery; manually installed mcc_maps packages always remain available." },
	{ "game.mcc_collections", _config_boolean, "true", "HALO_MCC_COLLECTIONS", _environment_value, _platform_all,
		"Group identified MCC packages into the bundled Workshop collections.\n"
		"Works with imported packages without Steam; reopen the map list after changing." },
	{ "game.mcc_skulls", _config_string, "\"\"", "HALO_MCC_SKULLS", _environment_value, _platform_desktop,
		"The MCC skulls on when an MCC map starts, as MCC's skull menu would turn\n"
		"them on: their names separated by commas (fog, black_eye, mythic, iron,\n"
		"famine, catch, anger, thunderstorm, thats_just_wrong, assassins, bandanna,\n"
		"boom, eye_patch, recession, blind, ghost, sputnik). A map's own scripts\n"
		"may turn skulls on and off after that. Xbox and Custom Edition maps are\n"
		"never affected." },
	{ "game.solo_skulls", _config_string, "\"\"", "HALO_SOLO_SKULLS", _environment_value, _platform_desktop,
		"Optional skull effects for local native solo maps, including CE.\n"
		"Comma-separated names: fog, black_eye, mythic, iron, famine, catch,\n"
		"anger, thunderstorm, thats_just_wrong, assassins, bandanna, boom,\n"
		"eye_patch, recession, blind, ghost, sputnik. Empty keeps stock rules.\n"
		"Set at map start/restart; never applies to network games or MCC maps.\n"
		"Uses existing skull hooks; unsupported names are skipped with a warning." },
#endif

	{ "game.bomb_spawns", _config_string, "\"\"", "HALO_BOMB_SPAWNS", _environment_value, _platform_all | _platform_server,
		"Where the bomb goes in a Bomb or Grifball game you host. Use it on\n"
		"maps where the spot halfway between the goals plays badly. Each entry\n"
		"is \"<map> <x> <y> [<z>]\", and commas separate entries. Name the map\n"
		"as a playlist does, like bloodgulch or timberland@ce. The bomb rests\n"
		"on the first ground under the point. With a z, that search starts a\n"
		"little above it. A map not listed uses the game's own spot. On Blood\n"
		"Gulch that is halfway between its teleporters' exits. On other maps\n"
		"it is halfway between the goals." },
	{ "game.bomb_arm_time", _config_real, "1.0", "HALO_BOMB_ARM_TIME", _environment_value, _platform_all | _platform_server,
		"In a Bomb or Grifball game you host, the seconds the bomb takes to arm\n"
		"once it is planted in the enemy goal, up to 10. A defender who reaches\n"
		"it in time saves it, and it resets with no score. Otherwise it goes\n"
		"off and scores. 0 scores the moment it is planted." },
	{ "game.bomb_open_pitch_speed", _config_integer, "0", "HALO_BOMB_OPEN_PITCH_SPEED", _environment_value,
		_platform_all | _platform_server,
		"Everyone's speed in a Grifball: Open Pitch game you host, in percent,\n"
		"from 50 to 200. The carrier's extra 115% stops at 200. 0 uses the\n"
		"game type's own, 175." },
	{ "game.bomb_open_pitch_carrier_health", _config_integer, "0", "HALO_BOMB_OPEN_PITCH_CARRIER_HEALTH",
		_environment_value, _platform_all | _platform_server,
		"The bomb carrier's health in a Grifball: Open Pitch game you host, in\n"
		"percent of everyone's, from 10 to 400. 0 uses the game type's own,\n"
		"400. With 400 resistance too, the carrier lives through one melee\n"
		"hit, not two." },
	{ "game.bomb_open_pitch_carrier_resistance", _config_integer, "0",
		"HALO_BOMB_OPEN_PITCH_CARRIER_RESISTANCE", _environment_value, _platform_all | _platform_server,
		"The bomb carrier's damage resistance in a Grifball: Open Pitch game\n"
		"you host, in percent, from 25 to 400. At 150 they take two thirds of\n"
		"the damage. 0 uses the game type's own, 400." },
	{ "game.bomb_open_pitch_carrier_shields", _config_string, "\"none\"", "HALO_BOMB_OPEN_PITCH_CARRIER_SHIELDS",
		_environment_value, _platform_all | _platform_server,
		"The bomb carrier's shields in a Grifball: Open Pitch game you host:\n"
		"\"none\", \"normal\" or \"overshield\". Everyone else has none." },
	{ "game.bomb_open_pitch_fumble", _config_boolean, "true", "HALO_BOMB_OPEN_PITCH_FUMBLE", _environment_value,
		_platform_all | _platform_server,
		"In a Grifball: Open Pitch game you host, a melee hit that doesn't kill\n"
		"the bomb carrier knocks the bomb out of their hands." },
	{ "game.defaults_answered", _config_integer, "0", "HALO_DEFAULTS_ANSWERED", _environment_value, _platform_all,
		"Fractum Halo sets this after it asks about changed defaults.\n"
		"Don't edit it." },
	{ "game.workshop_steam", _config_boolean, "false", "HALO_WORKSHOP_STEAM", _environment_value, _platform_desktop,
		"Let the Delta Guide's Workshop get MCC Workshop items itself: through the Steam\n"
		"client where it downloads them (Windows), else with the game's own Steam\n"
		"download, signed in once by scanning a QR code with the Steam app. Only while\n"
		"the Workshop tab is open. Off opens each item's page in Steam." },
	{ "game.steamcmd_account", _config_string, "\"\"", "HALO_STEAMCMD_ACCOUNT", _environment_value, _platform_desktop,
		"The Steam account steamcmd signs in with for the Workshop. Empty uses the one\n"
		"steamcmd saved. Never a password: steamcmd keeps its own sign-in." },
	{ "game.workshop_item_limit_mb", _config_integer, "8192", "HALO_WORKSHOP_ITEM_LIMIT_MB", _environment_value,
		_platform_desktop,
		"The largest Workshop item, in MB, the game's own Steam download takes." },
	{ "game.workshop_file_limit_mb", _config_integer, "4096", "HALO_WORKSHOP_FILE_LIMIT_MB", _environment_value,
		_platform_desktop,
		"The largest single file, in MB, the game's own Steam download takes." },
	/* ---- network */

	/* ---- bots */
	{ "bots.count", _config_integer, "0", "HALO_BOTS", _environment_value, _platform_all,
		"Computer players in a local multiplayer lobby: 0 to 127, up to 128\n"
		"total players including local controllers. System link and internet\n"
		"games do not use this setting." },
	{ "bots.skill", _config_string, "\"normal\"", "HALO_BOT_SKILL", _environment_value, _platform_all,
		"How well the bots play: \"recruit\", \"easy\", \"normal\", \"heroic\",\n"
		"\"veteran\" or \"legendary\" (how soon they react, how well they aim,\n"
		"how far they see, and how they fight: blows, grenades, strafes, retreats)." },
	{ "bots.teams", _config_string, "\"even\"", "HALO_BOT_TEAMS", _environment_value, _platform_all,
		"In team games: \"even\" puts the bots on both teams, evening them with\n"
		"the players; \"against\" puts them all on the team the players are not on." },

	{ "network.online", _config_boolean, "true", "HALO_NET_ONLINE", _environment_value,
		_platform_all | _platform_xbox | _platform_server, ONLINE_HELP },
	{ "network.lasting_invite", _config_boolean, "false", "HALO_NET_LASTING_INVITE", _environment_value,
		_platform_all | _platform_server,
		"Hosting on the internet: keep the same invite link from one run of the\n"
		"game to the next (a dedicated server's, to post somewhere), its key and\n"
		"token kept in lasting_invite.key in the save folder, which only you can\n"
		"read. Anyone with the link can always use it; a new password or going\n"
		"private still makes a new one, which is then kept. Copy that file to\n"
		"one machine alone." },
	{ "network.shared_bans", _config_string, "\"\"", "HALO_NET_SHARED_BANS", _environment_value,
		_platform_all | _platform_server,
		"Hosting: ban lists other hosts publish, taken as this host's own bans:\n"
		"their https:// addresses, with commas between them (FractumSeraph's\n"
		"servers' is https://halovps.fractumseraph.net/bans/shared.txt). Fetched\n"
		"at start and every 10 minutes into shared_bans.txt beside bans.txt; a\n"
		"machine whose hardware id (or address) is in one is refused. Name only\n"
		"lists whose publishers you trust. Empty: none." },
	{ "network.fair_play", _config_string, "\"refuse\"", "HALO_NET_FAIR_PLAY", _environment_value,
		_platform_all | _platform_server,
		"Hosting: check players' shots for cheats. \"refuse\" refuses a bullet's\n"
		"hit through a solid wall or far from where its shooter aimed (silent\n"
		"aim), and logs those, near misses of the checks, fast snaps of the aim\n"
		"and aim held on enemies behind walls (wallhacks) in fairplay.txt beside\n"
		"bans.txt; \"log\" only logs; \"off\" checks nothing. A dedicated\n"
		"server lists what it found with sv_suspects. Nothing is banned by\n"
		"itself." },
	{ "network.record_games", _config_boolean, "false", "HALO_NET_RECORD_GAMES", _environment_value, _platform_all | _platform_server,
		"Hosting: record every game to recordings\\ in the data folder (each\n"
		"player's position, aim, health and weapon every tick, their names,\n"
		"addresses and hardware ids, the fair play checks' verdicts, the kills and\n"
		"the map's walls), about 40 MB an hour, to watch again through any\n"
		"player's eyes at halo.fractumseraph.net/watch/. Keep the folder\n"
		"private." },
	{ "network.record_my_games", _config_boolean, "false", "HALO_NET_RECORD_MY_GAMES", _environment_value, _platform_all,
		"Record the network games you play, joined or hosted, to recordings\\\n"
		"in the data folder (in the browser, the browser's own storage on your\n"
		"device: never sent to the server; download them from the page's Game\n"
		"settings or the replay viewer), as you saw\n"
		"them: every player's position, aim, health and weapon, the world's\n"
		"vehicles, items and projectiles, the kills, scores and chat. No one's\n"
		"address or hardware id is kept. A joined game's players far from\n"
		"yours, or out of their sight, are less exact than a host's recording\n"
		"has them: the host sends them less often (every 2nd to 6th tick), and\n"
		"your game fills in between. Watch them again at\n"
		"halo.fractumseraph.net/watch/ (Open a recording; the browser build's\n"
		"are listed there)." },
	{ "network.record_player_view", _config_boolean, "false", "HALO_NET_RECORD_PLAYER_VIEW", _environment_value, _platform_all,
		"With Record My Games, capture your view in solo campaign, hosted or joined games.\n"
		"Press Alt+P in Solo on the same map and campaign region to review." },
	{ "network.record_game_audio", _config_boolean, "false", "HALO_NET_RECORD_GAME_AUDIO", _environment_value, _platform_all,
		"Save private Camera Review game sound in stereo without voice chat. Uses up to 5.8 MB per minute." },
	{ "network.record_actor_poses", _config_boolean, "false", "HALO_NET_RECORD_ACTOR_POSES", _environment_value, _platform_all,
		"Include animated characters, vehicles, weapons and modeled projectiles in private camera takes. Uses more disk space." },
	{ "network.recordings_megabytes", _config_integer, "2048", "HALO_NET_RECORDINGS_MEGABYTES", _environment_value,
		_platform_all | _platform_server,
		"How many megabytes of recordings (network.record_games,\n"
		"network.record_my_games) to keep: the oldest go first. 0 keeps them all." },
	{ "network.record_public", _config_boolean, "false", "HALO_NET_RECORD_PUBLIC", _environment_value, _platform_all | _platform_server,
		"Hosting, with network.record_games: also write each game's public copy\n"
		"to recordings\\public, for anyone to watch, live or again: no player's\n"
		"address or hardware id and no fair play verdicts, and the game as it is\n"
		"played held back network.record_public_delay seconds, so that no one\n"
		"watching can tell its players where the others are. recordings\\public\\\n"
		"live.json says which game is being written. Serve that folder alone." },
	{ "network.record_public_delay", _config_integer, "30", "HALO_NET_RECORD_PUBLIC_DELAY", _environment_value,
		_platform_all | _platform_server,
		"How many seconds the public copy (network.record_public) is held back\n"
		"while its game is played." },
	{ "network.record_public_megabytes", _config_integer, "2048", "HALO_NET_RECORD_PUBLIC_MEGABYTES",
		_environment_value, _platform_all | _platform_server,
		"How many megabytes of public copies (network.record_public) to keep:\n"
		"the oldest go first. 0 keeps them all." },
	{ "network.host_public", _config_boolean, "true", "HALO_NET_HOST_PUBLIC", _environment_value, _platform_all,
		"New internet games you host start as PUBLIC. false starts them as\n"
		"PRIVATE." },
#ifndef HALO_PORT_VOICE
	/* (OpenCE's voice chat's, network_voice.c: the browser build's alone, which
	has no Delta Peer; the desktop's and Android's voice chat is
	ChupathingyCE's, voice_game.c, whose settings these names are there) */
	{ "network.voice_lobby", _config_boolean, "true", "HALO_NET_VOICE_LOBBY", _environment_value, _platform_all,
		"Hosting: voice chat in the lobby, before and after a game, where every\n"
		"player hears every other." },
	{ "network.voice_mode", _config_string, "\"team_global_enemy_proximity\"", "HALO_NET_VOICE_MODE",
		_environment_value, _platform_all,
		"Hosting: voice chat in a game: \"off\"; \"team_proximity\" (teammates\n"
		"near); \"team_enemy_proximity\" (anyone near); \"team_global\" (all\n"
		"teammates); or \"team_global_enemy_proximity\" (all teammates, and\n"
		"enemies near). A game without teams has only enemies; co-op only\n"
		"teammates." },
	{ "network.voice_kbps", _config_integer, "24", "HALO_NET_VOICE_KBPS", _environment_value, _platform_all,
		"Hosting: the voices' quality, in the lobby and in a game, in kilobits a\n"
		"second (8 to 64)." },
	{ "network.voice_proximity", _config_real, "15.0", "HALO_NET_VOICE_PROXIMITY", _environment_value,
		_platform_all,
		"Hosting: how near (world units: 1 is about 3 metres) a player must be\n"
		"to be heard by proximity voice chat (5 to 100)." },
#endif
	{ "network.text_chat", _config_string, "\"on\"", "HALO_NET_TEXT_CHAT", _environment_value, _platform_all,
		"Hosting: the text chat: \"on\" (links in lines are refused), \"links\"\n"
		"(links allowed) or \"off\", in either case. Always off in a game a\n"
		"player hosts that is listed in the server browser (a public internet\n"
		"game); a dedicated server's follows this setting, listed or not." },
	{ "network.votekick", _config_boolean, "true", "HALO_NET_VOTEKICK", _environment_value, _platform_all,
		"Hosting: let the players vote to kick a player (the scoreboard's\n"
		"right-click, or the console's votekick; F1 or the D-pad's left votes\n"
		"yes, F2 or its right no). The yes votes needed are\n"
		"network.votekick_threshold's, counted once per address, and more yes\n"
		"than no." },
	{ "network.votekick_threshold", _config_string, "\"dynamic\"", "HALO_NET_VOTEKICK_THRESHOLD", _environment_value,
		_platform_all,
		"Hosting: the yes votes a vote (to kick, to end the game) needs, of the\n"
		"players who may vote: \"dynamic\", scaled with the players (more than\n"
		"half up to 8, 40% up to 32, 30% beyond); \"static\",\n"
		"network.votekick_percent of them. At least 2 either way." },
	{ "network.votekick_percent", _config_integer, "50", "HALO_NET_VOTEKICK_PERCENT", _environment_value,
		_platform_all,
		"Hosting: with network.votekick_threshold \"static\", the percentage of\n"
		"the players who may vote whose yes passes a vote (1 to 100, rounded\n"
		"up; a kick's never more than those who can vote)." },
	{ "network.vote_end_game", _config_boolean, "true", "HALO_NET_VOTE_END_GAME", _environment_value, _platform_all,
		"Hosting: let the players vote to end the game (\"!endgame\" in the chat;\n"
		"F1 votes yes, F2 no), counted as a vote to kick. The game ends with its\n"
		"scores, as sv_end_game ends it." },
	{ "network.votekick_minutes", _config_integer, "5", "HALO_NET_VOTEKICK_MINUTES", _environment_value,
		_platform_all,
		"Hosting: the minutes a player must have played on this server to start\n"
		"a vote to kick (0 to 60); to vote, 2 minutes or this, the less." },
	{ "network.votekick_ban_minutes", _config_integer, "30", "HALO_NET_VOTEKICK_BAN_MINUTES", _environment_value,
		_platform_all,
		"Hosting: the minutes a player kicked by a vote cannot join again (1 to\n"
		"1440)." },
	{ "network.map_share", _config_boolean, "true", "HALO_NET_MAP_SHARE", _environment_value, _platform_all,
		"Hosting: share CE maps and MCC packages automatically. MCC base\n"
		"resources are never sent; joiners need matching local copies.\n"
		"For a player without the game's Custom Edition map, send the map (from\n"
		"maps_ce, custom_maps...), and the resource maps it needs that the\n"
		"player lacks (bitmaps.map, sounds.map, loc.map). The game's other\n"
		"players help (network.map_seed)." },
	{ "network.map_share_upload", _config_integer, "1024", "HALO_NET_MAP_SHARE_UPLOAD", _environment_value,
		_platform_all,
		"Hosting: the most kilobytes a second the host sends of maps (16 to\n"
		"256000: 250 MB/s), so that the game's own traffic keeps the rest of\n"
		"the upload." },
	{ "network.map_seed", _config_boolean, "true", "HALO_NET_MAP_SEED", _environment_value, _platform_all,
		"Playing in another's game: help send its map to players who join\n"
		"without it, as a torrent's peers do (the pieces this machine has, at\n"
		"most network.map_seed_upload)." },
	{ "network.map_seed_upload", _config_integer, "256", "HALO_NET_MAP_SEED_UPLOAD", _environment_value,
		_platform_all,
		"Playing in another's game: the most kilobytes a second this machine\n"
		"sends of maps to other players (16 to 10240: 10 MB/s)." },
	{ "network.map_download", _config_boolean, "true", "HALO_NET_MAP_DOWNLOAD", _environment_value, _platform_all,
		"Allow map downloads when joining. MCC asks before downloading from\n"
		"the host. For Custom Edition, this allows automatic transfers from\n"
		"the game's players only when network.map_downloads is \"always\".\n"
		"Approved repository downloads use network.map_downloads separately." },
	{ "network.coop_public", _config_boolean, "false", "HALO_NET_COOP_PUBLIC", _environment_value, _platform_all,
		"New online co-op games start as PUBLIC. false starts them as PRIVATE." },
	{ "network.coop_team_wipe", _config_string, "\"auto\"", "HALO_NET_COOP_TEAM_WIPE", _environment_value,
		_platform_all,
		"On a team wipe, \"auto\" reverts private games and Halo 2, Halo 3\n"
		"and ODST campaigns. Other public games respawn. \"revert\" or\n"
		"\"respawn\" overrides that choice. A password does not make a PUBLIC\n"
		"game private. Reverting requires a saved checkpoint with the current\n"
		"players and machines; otherwise they respawn without a world reset.\n"
		"\"regroup\" respawns campaign allies together without a world reset.\n"
		"TEAM WIPE in Server Setup > Co-op Options writes its choice here." },
	{ "network.host_cheats", _config_boolean, "false", "HALO_NET_HOST_CHEATS", _environment_value,
		_platform_all | _platform_server, HOST_CHEATS_HELP },
	{ "network.forge_guest_edits", _config_boolean, "false", "HALO_NET_FORGE_GUEST_EDITS", _environment_value,
		_platform_desktop,
		"Allow compatible guests to request placement edits in a private Forge match." },
	{ "network.host_console_objects", _config_integer, "32", "HALO_NET_HOST_CONSOLE_OBJECTS", _environment_value,
		_platform_all | _platform_server, HOST_CONSOLE_OBJECTS_HELP },
	{ "network.tunnel_port", _config_integer, DEFAULT_TUNNEL_PORT, "HALO_NET_TUNNEL_PORT", _environment_value,
		_platform_all | _platform_xbox | _platform_server,
		"The UDP port for internet play. Forward it on your router if players\n"
		"can't join your games. 0 picks a new port each run. On desktop, a\n"
		"busy port falls back to a temporary port for this run." },
	{ "network.client_timeout_seconds", _config_integer, "15", "HALO_NET_CLIENT_TIMEOUT_SECONDS", _environment_value,
		_platform_all,
		"Seconds a host waits for a machine it hears nothing from before it\n"
		"drops it (5 to 300; the stock game's 15). Longer keeps players whose\n"
		"connection stalls (a browser tab in the background) at the cost of\n"
		"frozen players for longer when one really goes." },
#ifdef _WIN64
	{ "network.direct_ip_host", _config_boolean, "false", "HALO_NET_DIRECT_IP_HOST", _environment_value,
		_platform_desktop | _platform_server,
		"Answer public Direct IP searches (up to four replies per second). LAN and invite discovery stay available." },
#endif
	{ "network.allow_upnp", _config_boolean, "true", "HALO_NET_ALLOW_UPNP", _environment_value,
		_platform_all | _platform_server,
		"Ask your router to forward the internet play port (UPnP)." },
	{ "network.map_downloads", _config_string, "\"ask\"", "HALO_NET_MAP_DOWNLOADS", _environment_value,
		_platform_all,
		"Missing Custom Edition maps and verified playlist maps on join.\n"
		"\"ask\" prompts first, \"always\" downloads automatically and \"never\"\n"
		"skips downloads. A missing CE map comes from the host if the host\n"
		"shares it (network.map_share), else over BitTorrent (other players, the\n"
		"trackers and web seeds: maps.torrents), else from the HaloNet and\n"
		"HaloMaps archives (maps.archives), else from the community map\n"
		"repositories (maps.halonet.net and its mirrors, as Chimera downloads\n"
		"from), else from Chupathingy maps (network.maps_url). A map on its\n"
		"blacklist of maps that crash games is never played in another's game.\n"
		"A downloaded map is checked (against the index's info hash, or\n"
		"its size, CRC-32, header, name and the host's version) before it goes\n"
		"in maps_ce." },
#ifdef HALO_HOST_MAP_DOWNLOADS
	{ "network.map_downloads_from_host", _config_string, "\"off\"", "HALO_NET_MAP_DOWNLOADS_FROM_HOST",
		_environment_value, _platform_all,
		"When neither the community repositories nor Chupathingy maps have a\n"
		"missing Custom Edition map, get it from the game's host: \"off\" (the\n"
		"default), \"ask\" each time, or \"always\". Maps from hosts come\n"
		"straight from them, not from us, and we haven't checked them. Turn\n"
		"this on only if you're OK with that. Blocked maps stay blocked, and\n"
		"no map comes from a host until the blacklist is loaded." },
	{ "network.map_downloads_from_host_limit", _config_integer, "512", "HALO_NET_MAP_DOWNLOADS_FROM_HOST_LIMIT",
		_environment_value, _platform_all,
		"The largest map taken from a game's host, in MB: 16 to 768." },
#endif
	{ "network.maps_url", _config_string, "\"https://maps.chupathingy.org\"", "HALO_NET_MAPS_URL", _environment_value,
		_platform_all,
		"Chupathingy maps, where a missing map is looked for when the community\n"
		"repositories don't have it, and where the blacklist of maps that crash\n"
		"games comes from. Its index is signed, so a copy of it elsewhere works\n"
		"too. Leave it empty to turn it off: nothing is fetched from it and no\n"
		"map is blocked." },
	{ "network.playlist_downloads", _config_string, "\"ask\"", "HALO_NET_PLAYLIST_DOWNLOADS", _environment_value,
		_platform_all | _platform_old,
		"Legacy playlist preference. Choose Map Downloads to replace it." },
	{ "network.join_from_clipboard", _config_string, "\"never\"", "HALO_NET_JOIN_FROM_CLIPBOARD", _environment_value,
		_platform_all,
		"What to do with an invite link on the clipboard when Fractum Halo\n"
		"comes to the front: \"ask\", \"always\" to join it, or \"never\"." },
	{ "network.copy_to_clipboard", _config_boolean, "false", "HALO_NET_COPY_TO_CLIPBOARD", _environment_value,
		_platform_all,
		"Put a game's invite link on the clipboard when you start hosting it.\n"
		"With false, the log has the link, and the Gearbox menus' Server\n"
		"Settings copy it." },
	{ "network.public_lobby", _config_boolean, "true", "HALO_NET_PUBLIC_LOBBY", _environment_value,
		_platform_all | _platform_server, PUBLIC_LOBBY_HELP },
	{ "network.doorbell", _config_boolean, "true", "HALO_NET_DOORBELL", _environment_value, _platform_all,
		"With your copy linked to Delta, hear invites, friend requests and\n"
		"friends coming online right away instead of on the next check. The\n"
		"site rings a doorbell only this copy knows; nothing personal goes\n"
		"through it. false checks on the usual schedule only." },
	{ "network.ping_games", _config_boolean, "true", "HALO_NET_PING_GAMES", _environment_value, _platform_all,
		"Ping the hosts listed in Online Games. false shows estimated pings\n"
		"only." },
	{ "network.chat", _config_string, "\"on\"", "HALO_NET_CHAT", _environment_value, _platform_all,
		"Text chat in games you host: \"on\", \"team\" or \"off\"." },
	{ "network.chat_filter", _config_boolean, "true", "HALO_NET_CHAT_FILTER", _environment_value, _platform_all,
		"In games you host, block chat lines that have blocked words." },
	{ "network.chat_legacy", _config_boolean, "true", "HALO_NET_CHAT_LEGACY", _environment_value, _platform_all,
		"In games you host, let OpenCE players chat too while network.chat is\n"
		"on. Their own text chat is bridged in." },
	{ "network.keep_parties_together", _config_boolean, "true", "HALO_NET_KEEP_PARTIES_TOGETHER", _environment_value,
		_platform_all,
		"In team games you host, put a party's players on one team when the\n"
		"teams stay even." },
	{ "network.team_change", _config_string, "\"off\"", "HALO_NET_TEAM_CHANGE", _environment_value,
		_platform_all,
		"Team changes in team games you host: \"off\" (players keep their team,\n"
		"as on the Xbox), \"balanced\" or \"allow\"." },
	{ "network.team_change_margin", _config_integer, "1", "HALO_NET_TEAM_CHANGE_MARGIN", _environment_value,
		_platform_all,
		"For \"balanced\": how many more players one team may have, from 0 to\n"
		"16." },
	{ "network.allow_player_names", _config_boolean, "false", "HALO_NET_ALLOW_PLAYER_NAMES", _environment_value, _platform_all,
		"In games you host, let players show names above heads\n"
		"(display.player_names). Off plays as the Xbox did: a name shows only\n"
		"on the player aimed at." },
	{ "network.allow_shield_look", _config_boolean, "false", "HALO_NET_ALLOW_SHIELD_LOOK", _environment_value, _platform_all,
		"Allow players to choose Enhanced stock shields with display.shield_look.\n"
		"Off keeps Classic in multiplayer. Co-op always uses each player's choice." },
	{ "network.kill_feed", _config_boolean, "true", "HALO_NET_KILL_FEED", _environment_value, _platform_all,
		"Let players choose whether to see other players' kills and deaths\n"
		"(display.kill_feed) in games you host. Off limits everyone to their\n"
		"own kills and deaths." },
	{ "network.item_respawn", _config_integer, "0", "HALO_NET_ITEM_RESPAWN", _environment_value, _platform_all,
		"Seconds between multiplayer weapon and powerup spawn checks (1 to 600).\n"
		"0 keeps the map's timing. Extraction's pooled pads use their own schedule." },
	{ "network.allow_follow_camera", _config_boolean, "false", "HALO_NET_ALLOW_FOLLOW_CAMERA", _environment_value,
		_platform_all,
		"In games you host, let players watch a living player's view while\n"
		"they wait to respawn (display.follow_camera). Off plays as the Xbox\n"
		"did: the death camera alone." },
	{ "network.late_join_hold", _config_boolean, "false", "HALO_NET_LATE_JOIN_HOLD", _environment_value,
		_platform_all,
		"In games you host, players who join a game in progress watch until\n"
		"the next game starts. Off spawns them at once, as Halo does." },
#ifdef HALO_PORT_VOICE
	/* ---- voice chat in games you host (port/linux/game/voice_game.c) */
	{ "network.voice", _config_boolean, "true", "HALO_NET_VOICE", _environment_value, _platform_all,
		"Relay voice chat in games you host. Only players who turned voice on\n"
		"talk or hear it." },
	{ "network.voice_team", _config_boolean, "true", "HALO_NET_VOICE_TEAM", _environment_value, _platform_all,
		"In games you host, players may talk to their team. Authored operations\n"
		"use the assigned squad, or faction when unsquadded. All local players\n"
		"sharing one machine must use the same group for private TEAM radio." },
	{ "network.voice_proximity", _config_boolean, "true", "HALO_NET_VOICE_PROXIMITY", _environment_value,
		_platform_all,
		"In games you host, players may talk to anyone near them." },
	{ "network.voice_everyone", _config_boolean, "false", "HALO_NET_VOICE_EVERYONE", _environment_value,
		_platform_all,
		"In games you host, players may talk to everyone in the game." },
	{ "network.voice_party", _config_boolean, "true", "HALO_NET_VOICE_PARTY", _environment_value, _platform_all,
		"In games you host, players may talk to their party." },
	{ "network.voice_lobby", _config_boolean, "true", "HALO_NET_VOICE_LOBBY", _environment_value, _platform_all,
		"In games you host, everyone hears everyone in the lobby and after a\n"
		"game." },
	{ "network.voice_range", _config_integer, "15", "HALO_NET_VOICE_RANGE", _environment_value, _platform_all,
		"How near is near for proximity voice, in world units (5 to 100)." },
	{ "network.voice_kbps", _config_integer, "24", "HALO_NET_VOICE_KBPS", _environment_value, _platform_all,
		"Voice quality in games you host, in kbps (8 to 64). Higher costs you\n"
		"more upload: about 10 KB/s for each talker and each listener at 24." },
#endif
	{ "network.block_mouse_aim_assist", _config_boolean, "false", "HALO_NET_BLOCK_MOUSE_AIM_ASSIST", _environment_value,
		_platform_all | _platform_server,
		"Turn off mouse aim assist for everyone in games you host." },
	{ "network.shield_effects", _config_string, "\"stock\"", "HALO_NET_SHIELD_EFFECTS", _environment_value, _platform_all,
		"Host: the shield effects every player of a network game sees, whatever\n"
		"their own: \"stock\", \"glow\", \"light_show\", \"overshield\",\n"
		"\"glow_overshield\" or \"light_show_overshield\" (display.shield_glow,\n"
		"its light_show intensity, display.overshield_effect); \"players\": not\n"
		"synced, each player sees their own settings'. An online co-op game is\n"
		"always each player's own. SHIELD EFFECTS in Server Setup > Player\n"
		"Options writes its choice here." },
	{ "network.fire_origins", _config_boolean, "true", "HALO_NET_FIRE_ORIGINS", _environment_value, _platform_all,
		"Host: whether a reported hit the shooter's camera had no line of sight\n"
		"to may still count from where their machine says the shot left, when\n"
		"that is not the camera (a VR build's hand: past a corner the camera is\n"
		"behind), no further than a player leaning out and an arm, and in front\n"
		"of the eye. false: from the camera and vehicles' guns only." },
	{ "network.coop_own_friendly_fire", _config_boolean, "true", "HALO_NET_COOP_OWN_FRIENDLY_FIRE",
		_environment_value, _platform_all,
		"Whether this machine's players hurt, and are hurt by, the other players\n"
		"of an online co-op game: two players hurt each other only if both have\n"
		"it true. FRIENDLY FIRE in that game's pause menu writes its choice\n"
		"here. A player away from the controls for over 70 seconds is hurt by\n"
		"every player, whatever either chose." },
#if defined(HALO_HALO2)
	/* (Halo 2 mode's Subtitles: h2_menu.c's screen writes it, h2_script_text.c
	shows a cutscene's lines only when it is "on") */
	{ "game.h2_subtitles", _config_string, "\"auto\"", "HALO_H2_SUBTITLES", _environment_value,
		_platform_all | _platform_when_used,
		"Halo 2 mode only: the Subtitles choice in Halo 2's settings, \"auto\"\n"
		"(the default, Automatic), \"on\" or \"off\". Cutscene lines show only\n"
		"when it is \"on\"." },
	/* (Halo 2 mode's chosen skulls: h2_skulls.c's chosen_mask reads it once,
	h2_skull_choose writes it as the Campaign screen's EXTRAS change) */
	{ "game.h2_skulls", _config_integer, "0", "HALO_H2_SKULLS", _environment_value,
		_platform_all | _platform_when_used,
		"Halo 2 mode only: the skulls chosen in the Campaign screen's EXTRAS, a\n"
		"mask: 1 Envy, 2 Grunt Birthday Party, 4 Assassins, 8 Thunderstorm, 16\n"
		"Famine, 32 IWHBYD, 64 Blind, 128 Ghost, 256 Black Eye, 512 Catch, 1024\n"
		"Sputnik, 2048 Iron, 4096 Mythic, 8192 Anger, 16384 Whuppopotamus. 0,\n"
		"the default, is none. Campaign levels only." },
	/* (h2_level.c's h2_level_blue_windshield) */
	{ "game.h2_blue_windshield", _config_boolean, "false", "HALO_H2_BLUE_WINDSHIELD", _environment_value,
		_platform_all | _platform_when_used,
		"Halo 2 mode only: true draws a vehicle's glass as earlier versions did,\n"
		"a blue sheet with the reflection added, in place of Halo 2's tinted\n"
		"glass. From the next level." },
#endif
	{ "network.host_spectates", _config_boolean, "false", "HALO_NET_HOST_SPECTATES", _environment_value, _platform_all,
		"In network games you host, your players watch and never spawn: a\n"
		"neutral host without a dedicated server. Off by default." },
	{ "network.air_turn_aim", _config_boolean, "false", "HALO_NET_AIR_TURN_AIM", _environment_value,
		_platform_all,
		"In games you host (and games you play alone), a shot fired while\n"
		"turned around in mid-air goes where you aim (the \"180 glitch\" fixed).\n"
		"Off plays as the Xbox did: the shot leaves at an angle." },
#if HALO_MPBOTS
	/* ---- the multiplayer bots (port/linux/game/mpbots.c, mpbots_lobby.c) */
	{ "mpbots.count", _config_integer, "0", "HALO_MPBOTS_COUNT", _environment_value,
		_platform_all | _platform_xbox,
		"Computer players (bots) in a split screen multiplayer game, or in a\n"
		"system link game you host: 0 (the default) to 15 join its lobby with\n"
		"the players, as far as the game has room. In a game you host, the\n"
		"bots fill the slots left, so 15 fills a 16 player game. On the\n"
		"original Xbox, a build with the bots in it (Warthog's --xbox-bots)\n"
		"takes their memory only while it hosts a game with them." },
	{ "mpbots.public", _config_boolean, "false", "HALO_MPBOTS_PUBLIC", _environment_value,
		_platform_all | _platform_xbox,
		"Bots in the public internet games you host too (the ones anyone may\n"
		"join from the game list). false (the default) keeps them to split\n"
		"screen and system link games, and private ones." },
	{ "mpbots.dedicated", _config_boolean, "false", "HALO_MPBOTS_DEDICATED", _environment_value, _platform_desktop,
		"Bots on a dedicated server too: mpbots.count of them wait in its\n"
		"lobby and play its games, a slot kept free for the next person, one\n"
		"leaving as each person joins. The game list counts people alone, and\n"
		"a server with only bots waits as an empty one does. false (the\n"
		"default): none, as before. Never on a matchmaking server." },
	{ "mpbots.teams", _config_string, "\"even\"", "HALO_MPBOTS_TEAMS", _environment_value,
		_platform_all | _platform_xbox,
		"In a split screen team game: \"even\" puts the bots on both teams,\n"
		"evening them with the players; \"against\" puts them all on the team\n"
		"the players are not on." },
	{ "mpbots.skill", _config_string, "\"normal\"", "HALO_MPBOTS_SKILL", _environment_value,
		_platform_all | _platform_xbox,
		"How well the bots play: \"easy\", \"normal\", \"heroic\" or \"legendary\",\n"
		"scaled as Halo CE's difficulty scales its AI: how soon they react, how\n"
		"well they aim and fire, their grenades and blows, their damage to\n"
		"players and how much players' damage hurts them. \"mixed\" gives each\n"
		"bot its own of the four, drawn afresh for each game." },
	{ "mpbots.vehicles", _config_boolean, "true", "HALO_MPBOTS_VEHICLES", _environment_value,
		_platform_all | _platform_xbox,
		"The bots drive and ride the map's vehicles (Warthogs, Ghosts and\n"
		"Scorpions) to goals a long way off; false keeps them on foot." },
	{ "mpbots.routes", _config_string, "\"direct\"", "HALO_MPBOTS_ROUTES", _environment_value,
		_platform_all | _platform_xbox,
		"The ways the bots go to their goals: \"direct\" (the shortest way),\n"
		"\"lanes\" (the attackers spread over the map's side lanes, flanking) or\n"
		"\"mixed\" (most direct, a few on the side lanes)." },
#endif
#ifdef HALO_HALO2
	/* (Halo 3 mode only: port/linux/game/halo3/h3_host_migration.c) */
	{ "network.host_migration", _config_boolean, "true", "HALO_NET_HOST_MIGRATION", _environment_value,
		_platform_all,
		"Halo 3 games a player hosts: when the host leaves or is lost, another\n"
		"player's machine takes the game over and it goes on. A host with it\n"
		"on tells its players each other's addresses; a player with it on can\n"
		"become the host. The host's bots, the lobby and the scores move too.\n"
		"LAN games only for now. On by default; off ends the game when the\n"
		"host leaves." },
#endif
#ifdef HALO_HALO2
	/* (Halo 2 mode's multiplayer numbers: port/linux/game/halo2/h2_xbox_tags.c) */
	{ "halo2.gameplay", _config_string, "\"xbox\"", "HALO_H2_GAMEPLAY", _environment_value,
		_platform_desktop | _platform_server | _platform_when_used,
		"Halo 2 mode only: the multiplayer numbers (weapon spread, grenades,\n"
		"melee and bullet damage, Beaver Creek's teleporter exits). \"xbox\" (the\n"
		"default): the Xbox's last title update's, on Xbox and MCC maps alike;\n"
		"MCC's maps have them already. \"disc\": the Xbox disc's, before any\n"
		"update. From the next map. Set it as the host has it." },
	/* (the one Play row of each game: which set of its files it plays,
	halo2_files.c's halo2_files_row_set; h3_menu_basic.c reads Halo 3's) */
	{ "halo2.menus", _config_string, "\"xbox\"", "HALO_H2_MENUS", _environment_value,
		_platform_desktop | _platform_when_used,
		"Halo 2's files and menus, where both sets are here: \"xbox\" (the\n"
		"default) plays your Xbox files, \"mcc\" plays MCC's. With one set here,\n"
		"that one plays. HALO 2 MENUS in Settings. At the next start." },
	{ "halo3.menus", _config_string, "\"xbox360\"", "HALO_H3_MENUS", _environment_value,
		_platform_desktop | _platform_when_used,
		"Halo 3's files and menus, where both sets are here: \"xbox360\" (the\n"
		"default) plays your Xbox 360 files, \"mcc\" plays MCC's. With one set\n"
		"here, that one plays. HALO 3 MENUS in Settings. At the next start." },
	/* (halo3/h3_front_screens.inc and h3_front_scene.inc) */
	{ "halo3.front_end", _config_string, "\"auto\"", "HALO_H3_FRONT_END", _environment_value,
		_platform_all | _platform_when_used,
		"Halo 3's menus: \"auto\" (the default) Halo 3's own where your files\n"
		"have mainmenu.map (the Xbox 360's), else Chupathingy's own; \"chupathingy\"\n"
		"Chupathingy's own with any files; \"basic\" the earlier plain menus.\n"
		"MENU STYLE in Halo 3's Settings. At the next start." },
	{ "halo3.menu_background", _config_string, "\"level\"", "HALO_H3_MENU_BACKGROUND", _environment_value,
		_platform_all | _platform_when_used,
		"Behind Chupathingy's own Halo 3 menus: \"level\" (the default) a live\n"
		"multiplayer level of your files, the camera turning slowly over it,\n"
		"and its views after a game, so the menus are back at once; \"live\" the\n"
		"level every time (made again at each return); \"still\" the level held\n"
		"still; \"plain\" none. At the next return to the menus." },
	{ "halo3.menu_background_map", _config_string, "\"\"", "HALO_H3_MENU_BACKGROUND_MAP", _environment_value,
		_platform_all | _platform_when_used,
		"The multiplayer level behind Chupathingy's own Halo 3 menus, by its map's\n"
		"file name (\"riverworld\", \"guardian\"...). Empty (the default): the\n"
		"open-air level last played, else the first of them in your files." },
	/* (halo3/h3_film.c) */
	{ "halo3.films_record", _config_boolean, "true", "HALO_H3_FILMS_RECORD", _environment_value,
		_platform_all | _platform_when_used,
		"Halo 3 and ODST: each game this machine runs (one it hosts, or a\n"
		"local one) recorded as a film, as Halo 3 did: the save folder's\n"
		"halo3/films/recent, the 25 newest kept. Never in a determinism check." },
	{ "halo3.film_play", _config_string, "\"\"", "HALO_H3_FILM_PLAY", _environment_value,
		_platform_all | _platform_when_used,
		"Halo 3 and ODST: a film to play back (its path): the game it\n"
		"recorded hosted again with its players, each tick the film's\n"
		"actions, its checks compared. For tests; Theater is to come." },
	{ "halo3.film_verify", _config_boolean, "false", "HALO_H3_FILM_VERIFY", _environment_value,
		_platform_all | _platform_when_used,
		"Halo 3 and ODST: with halo3.film_play, quits at the film's end: 0\n"
		"when the game stayed in sync with it, 3 when it did not." },
#endif
#if defined(HALO_HALO2)
	/* (h2_materials_render.c's h2_materials_tier, read again as the settings
	change) */
	{ "halo2.materials", _config_string, "\"full\"", "HALO_H2_MATERIALS", _environment_value,
		_platform_all | _platform_when_used,
		"Halo 2 mode only: how a Halo 2 level's materials are drawn: \"full\" (the\n"
		"default, as Halo 2 draws them) or \"cheap\". Changes at once." },
	/* (h2_shadows.c's h2_shadows_tier; empty is each build's own) */
	{ "halo2.shadows", _config_string, "\"\"", "HALO_H2_SHADOWS", _environment_value,
		_platform_all | _platform_when_used,
		"Halo 2 mode only: objects' shadows on a Halo 2 level: \"full\" (as Halo 2\n"
		"draws them: four a view, fading with distance; display.lighting \"max\"\n"
		"casts them from the level's sun), \"cheap\" (every one, as the Xbox\n"
		"draws Halo's), \"stencil\" (full's, drawn as hard stencil shadow\n"
		"volumes: STENCIL SHADOWS in Settings; computers, not on the OpenGL\n"
		"renderer) or \"off\". Empty, the default, is \"full\" on computers\n"
		"and \"off\" on Android and the Vita. Changes at once." },
	/* (ragdolls_props.c's props_tier) */
	{ "halo2.physics", _config_string, "\"\"", "HALO_H2_PHYSICS", _environment_value,
		_platform_all | _platform_when_used,
		"Halo 2 mode only: whether a Halo 2 level's crates and other loose\n"
		"objects move: \"full\", \"reduced\" (fewer at once) or \"off\" (each stays\n"
		"where the level puts it). Empty, the default, is \"full\" (\"reduced\"\n"
		"on the Vita). Changes at once." },
	/* (h2_jolt_hull.c's h2_jolt_hull_setting, read as each map starts) */
	{ "halo2.physics_engine", _config_string, "\"classic\"", "HALO_H2_PHYSICS_ENGINE", _environment_value,
		_platform_all | _platform_when_used,
		"Halo 2 mode only, a test: \"rukus\" puts the Warthogs' and the\n"
		"Scorpion's hulls on Rukus, our physics module, under Halo 2's own\n"
		"handling. \"classic\", the default, plays them as before. In a game\n"
		"you join, the host's choice is used. From the next map." },
	/* (player_models.c's player_models_enabled, read once) */
	{ "halo2.player_models", _config_boolean, "false", "HALO_PLAYER_MODELS", _environment_value,
		_platform_all | _platform_when_used,
		"Halo 2 mode only: true turns on the player models from the maps folder.\n"
		"false, the default, plays every player as the Spartan. At the next\n"
		"start." },
#endif
	{ "network.hit_line_of_sight", _config_boolean, "true", "HALO_NET_HIT_LINE_OF_SIGHT", _environment_value,
		_platform_all | _platform_server,
		"In games you host, refuse a player's hits through walls: the shot (or\n"
		"the explosion) needs a clear line to its target. Turn it off if good\n"
		"hits are refused." },
#ifdef HALO_HALO2
	/* (Halo 2 mode, network_damage.c, #4042) */
	{ "network.hit_line_of_sight_halo2", _config_boolean, "true", "HALO_NET_HIT_LINE_OF_SIGHT_HALO2",
		_environment_value, _platform_all | _platform_server,
		"In Halo 2 games you host, refuse hits through walls, as\n"
		"network.hit_line_of_sight does, whatever it says (on by default).\n"
		"Off: Halo 2 games follow network.hit_line_of_sight. Halo 1 and\n"
		"Halo 3 games follow network.hit_line_of_sight alone." },
#endif
	{ "network.max_machines_per_address", _config_integer, "0", "HALO_NET_MAX_MACHINES_PER_ADDRESS",
		_environment_value, _platform_all,
		"In games you host, the most machines that may join from one internet\n"
		"address, from 1 to 16. 0 means no limit. Players on your local\n"
		"network are never limited." },
	{ "network.late_join_wait", _config_integer, "5", "HALO_NET_LATE_JOIN_WAIT", _environment_value,
		_platform_all | _platform_server | _platform_xbox | _platform_console_gl,
		"In games you host, how many seconds a machine that joins a game in\n"
		"progress waits after its first player is in, so the players on its\n"
		"other controllers can join too (split screen), from 0 to 30. It starts\n"
		"sooner when all reported players are in, or at four if unknown. 0 skips this wait." },
	{ "network.pregame_load_timeout", _config_integer, "90", "HALO_NET_PREGAME_LOAD_TIMEOUT", _environment_value,
		_platform_all | _platform_server | _platform_xbox | _platform_console_gl,
		"In games you host, how many seconds past the lobby's countdown a\n"
		"machine may take to load the map before it is dropped and the game\n"
		"starts without it, from 0 to 3600. 0 waits for ever." },
	{ "network.lobby_timeout", _config_integer, "30", "HALO_NET_LOBBY_TIMEOUT", _environment_value,
		_platform_all | _platform_server | _platform_xbox | _platform_console_gl,
		"In games you host, how many seconds a machine in the lobby that has\n"
		"the map may be silent before it is dropped (frozen, or its network\n"
		"gone), from 0 to 3600. 0 never drops it." },
	{ "network.coop_friendly_fire", _config_string, "\"on\"", "HALO_NET_COOP_FRIENDLY_FIRE", _environment_value,
		_platform_all,
		"Friendly fire in online co-op: \"off\", \"on\", \"shields_only\" or\n"
		"\"explosives_only\" (FRIENDLY FIRE in co-op's Server Setup > Co-op\n"
		"Options writes its choice here). Their AI allies they hurt as\n"
		"network.coop_ally_friendly_fire says." },
	{ "network.coop_ally_friendly_fire", _config_boolean, "true", "HALO_NET_COOP_ALLY_FRIENDLY_FIRE",
		_environment_value, _platform_all,
		"Whether the players of an online co-op game hurt their AI allies (the\n"
		"Marines, Captain Keyes, the Sentinels while they are allies), as in the\n"
		"campaign; false, the players' weapons, grenades and vehicles do them\n"
		"no harm. ALLY FRIENDLY FIRE in co-op's Server Setup > Co-op Options\n"
		"writes its choice here." },
	{ "network.coop_player_collisions", _config_boolean, "true", "HALO_NET_COOP_PLAYER_COLLISIONS", _environment_value,
		_platform_all,
		"Players bump into each other in online co-op." },
	{ "network.coop_script_adaptations", _config_boolean, "true", "HALO_NET_COOP_SCRIPT_ADAPTATIONS", _environment_value,
		_platform_all,
		"Host: adapt legacy campaign scripts for extra co-op players. Default\n"
		"on: player0's actions include followers, gates gather players and\n"
		"visibility/save tests may accept any player. Turn off for authored\n"
		"operations using exact player lists and individual actions. Native\n"
		"script authority, replication, explicit teleports and empty-player\n"
		"wait protection remain. Changes apply at the next map start.\n"
		"This does not implement squad objectives." },
	{ "network.vehicle_riding", _config_boolean, "false", "HALO_NET_VEHICLE_RIDING", _environment_value, _platform_all,
		"Host: the base setting: players standing on a moving vehicle are\n"
		"carried by it (co-op's options in Server Setup set it). In\n"
		"multiplayer each gametype's VEHICLE RIDING rule overrides it (a\n"
		"gametype without the rule is off), and a dedicated server's co-op\n"
		"entry may with +riding. A map's own choice still wins. Changes count\n"
		"from the next map." },
	{ "network.coop_enemies_mode", _config_string, "\"per_player\"", "HALO_NET_COOP_ENEMIES_MODE", _environment_value,
		_platform_all,
		"Extra enemies in online co-op: \"none\", \"per_player\" or \"multiplier\".\n"
		"\"per_player\" uses network.coop_enemies. \"multiplier\" uses\n"
		"network.coop_enemies_multiplier." },
	{ "network.firefight_encounter", _config_boolean, "false", "HALO_NET_FIREFIGHT_ENCOUNTER", _environment_value,
		_platform_all,
		"Host: run a built-in encounter after all present co-op players leave\n"
		"the opening. Default: a nearby Grunt; explicit actor/spawn selection\n"
		"uses the map's loaded tags and native encounter locations. Defaults to\n"
		"three waves and two initial enemies; wave_limit and initial_enemies\n"
		"configure those host rules. Carrier children join the same 32-body\n"
		"tracker. 100 team points per final death. Source only, unverified.\n"
		"Map scripts keep running. Recognized Spark native round scripts\n"
		"disable this director; leave off for other authored wave controllers." },
	{ "network.firefight_wave_limit", _config_integer, "3", "HALO_NET_FIREFIGHT_WAVE_LIMIT", _environment_value,
		_platform_all,
		"Host: built-in Firefight waves before victory, 1 to 999. Zero repeats\n"
		"waves until defeat or exit, following Faber's zero-limit survival rule.\n"
		"Invalid values retain three waves. Fixed at map start; recognized\n"
		"authored scripts still disable this director. No new raid timer.\n"
		"Not complete Zombie/Extraction integration or large-horde proof." },
	{ "network.firefight_waves_per_round", _config_integer, "0", "HALO_NET_FIREFIGHT_WAVES_PER_ROUND", _environment_value,
		_platform_all,
		"Host: group built-in Firefight waves into rounds (1 to 32). Zero keeps\n"
		"continuous waves. Round breaks give the team more recovery time.\n"
		"The overall wave limit and shared lives still apply." },
	{ "network.firefight_rounds_per_set", _config_integer, "0", "HALO_NET_FIREFIGHT_ROUNDS_PER_SET", _environment_value,
		_platform_all,
		"Host: group Firefight rounds into sets (1 to 32) when rounds are enabled.\n"
		"Zero plays rounds without sets. Set breaks give the team extra recovery\n"
		"time. Both grouping settings are fixed when the map starts." },
	{ "network.firefight_gear", _config_boolean, "false", "HALO_NET_FIREFIGHT_GEAR", _environment_value,
		_platform_desktop,
		"Host: share Extraction's persistent weapon/grenade stash with\n"
		"built-in Firefight. Saved local profiles or verified host-bound remote\n"
		"identities reserve compatible gear at live spawn. Death/disconnect\n"
		"loses deployed gear; finite victory or an authored activation/return\n"
		"point recovers carried loot once. When all living players evacuate,\n"
		"the encounter ends; hub deployment can rejoin before then. Endless gear\n"
		"requires the existing native Extraction hub/controls/volumes.\n"
		"Default off, frozen at map start. Authored encounters keep their\n"
		"own director. Use game.extraction for authored Extraction. Gameplay\n"
		"acceptance, endless evacuation and full Zombie Survival remain open." },
	{ "network.firefight_initial_enemies", _config_integer, "2", "HALO_NET_FIREFIGHT_INITIAL_ENEMIES", _environment_value,
		_platform_all,
		"Host: built-in Firefight initial enemies per wave, 1 to 32. Invalid\n"
		"values retain two. Carrier children share the existing 32-body tracker;\n"
		"capacity or native spawn failure aborts the encounter. Native pools and\n"
		"resource limits are unchanged. Fixed at map start; unverified source.\n"
		"Loaded Flood variants can use existing actor selection; no new AI." },
	{ "network.firefight_actor", _config_string, "\"\"", "HALO_NET_FIREFIGHT_ACTOR", _environment_value,
		_platform_all,
		"Host: loaded actor-variant tag path without extension for the built-in\n"
		"encounter. Empty keeps the nearby-Grunt selection. Explicit missing\n"
		"tags abort rather than substituting enemies; native faction is kept." },
	{ "network.firefight_wave_growth", _config_integer, "0", "HALO_NET_FIREFIGHT_WAVE_GROWTH", _environment_value,
		_platform_all,
		"Host: additional initial enemies after each cleared built-in Firefight\n"
		"wave, 0 to 32. Zero/invalid values keep a fixed wave size. Total initial\n"
		"enemies saturate at the existing 32-body tracker; carrier children still\n"
		"need room in that same tracker, and capacity/placement failure aborts.\n"
		"Fixed at map start; authored scripts own their progression. No native\n"
		"pool increase, new director or population proof. Unverified source." },
	{ "network.firefight_spawn_encounter", _config_string, "\"\"", "HALO_NET_FIREFIGHT_SPAWN_ENCOUNTER", _environment_value,
		_platform_all,
		"Host: exact native scenario encounter name supplying a squad start in\n"
		"the loaded BSP. Requires firefight_actor. Empty uses an existing nearby\n"
		"actor's origin. Selects placement only, not wave/group rules or JSON." },
	{ "network.firefight_scripted_extras", _config_boolean, "false", "HALO_NET_FIREFIGHT_SCRIPTED_EXTRAS", _environment_value,
		_platform_all, "Apply co-op Extra Enemies to gs_firefight, gs_ff_reset or gs_ff_bootstrap rounds. Off preserves scripted counts." },
	{ "network.firefight_mix", _config_integer, "0", "HALO_NET_FIREFIGHT_MIX", _environment_value,
		_platform_all, "Nearby hostiles: 0 default, 1 mixed, 2 Covenant, 3 Flood, 4 Grunts, 5 Elites, 6 Jackals, 7 Hunters, 8 hostile UNSC." },
	{ "network.firefight_require_airlift", _config_boolean, "false", "HALO_NET_FIREFIGHT_REQUIRE_AIRLIFT", _environment_value,
		_platform_all, "Require native Pelican and Spirit routes for the selected runtime wave factions." },
	{ "network.firefight_origin", _config_integer, "0", "HALO_NET_FIREFIGHT_ORIGIN", _environment_value,
		_platform_all, "Spawn around the usual anchor (0), each variant (1), or the farthest matching actor (2)." },
	{ "network.firefight_leader_every", _config_integer, "0", "HALO_NET_FIREFIGHT_LEADER_EVERY", _environment_value,
		_platform_all, "Lead every Nth wave with an available Hunter or Elite. Zero disables leaders." },
	{ "network.firefight_active_limit", _config_integer, "32", "HALO_NET_FIREFIGHT_ACTIVE_LIMIT", _environment_value,
		_platform_all,
		"Concurrent director enemies (1-32). Native carrier children can exceed this limit." },
	{ "network.firefight_spawn_interval", _config_integer, "0", "HALO_NET_FIREFIGHT_SPAWN_INTERVAL", _environment_value,
		_platform_all,
		"Seconds between director spawns in a wave (0-60). Zero fills available slots immediately." },
	{ "network.firefight_points_per_kill", _config_integer, "100", "HALO_NET_FIREFIGHT_POINTS_PER_KILL", _environment_value,
		_platform_all,
		"Team points per Firefight enemy death (0-10000). Does not scale individual kill counts." },
	{ "network.firefight_lives", _config_integer, "7", "HALO_NET_FIREFIGHT_LIVES", _environment_value,
		_platform_all,
		"Host: shared lives for the built-in Firefight encounter, 0 to 99. Each\n"
		"actual player death spends one to reserve that player's respawn. The\n"
		"last paid respawn still completes at zero; later deaths get none. An\n"
		"unfunded team wipe ends in defeat. A full world\n"
		"checkpoint revert restarts the encounter with zero score and its\n"
		"original lives; a respawn-only wipe keeps progress and spent lives." },
	{ "network.firefight_resupply", _config_boolean, "false", "HALO_NET_FIREFIGHT_RESUPPLY", _environment_value,
		_platform_all,
		"Host: refill living players' carried weapon reserves and battery charge\n"
		"between continuing Firefight waves. Fixed at map start. Does not refill\n"
		"loaded magazines, cancel reloads or grant equipment. Off by default." },
	{ "network.coop_allied_weapon_exchange", _config_boolean, "false", "HALO_NET_COOP_ALLIED_WEAPON_EXCHANGE",
		_environment_value, _platform_all,
		"Allow holding the ordinary weapon-swap button to trade held weapons\n"
		"with an on-foot campaign ally. The host decides the trade. Enable\n"
		"on each peer for matching prompts. Off by default." },
	{ "network.coop_pickups", _config_string, "\"none\"", "HALO_NET_COOP_PICKUPS", _environment_value, _platform_all,
		"Extra campaign weapons, grenades, health kits, overshields and camouflage.\n"
		"Modes: \"none\", \"per_player\" (coop_enemies percent per extra player),\n"
		"or \"multiplier\" (coop_enemies_multiplier times as many), up to 8 times\n"
		"the original pickups. Only safe nearby places receive copies." },
	{ "network.coop_vehicle_rescue", _config_boolean, "false", "HALO_NET_COOP_VEHICLE_RESCUE", _environment_value,
		_platform_desktop, "Keep a campaign crew in its vehicle during host rescues and loading-zone gathers when space permits." },
	{ "network.coop_vehicles", _config_string, "\"none\"", "HALO_NET_COOP_VEHICLES", _environment_value, _platform_all,
		"Extra campaign vehicles: \"none\", \"per_player\" or \"multiplier\".\n"
		"After a player clears its unloaded starting place by both bounding\n"
		"radii plus 15 percent, make one more there, up to\n"
		"floor((players - 1) * coop_enemies * 2 / 300) extras, or floor((coop_enemies_multiplier - 1) * 2 / 3) in static mode.\n"
		"The host alone creates them, and waits while the starting place is blocked." },
	{ "network.coop_enemies", _config_integer, "50", "HALO_NET_COOP_ENEMIES", _environment_value, _platform_all,
		"Extra enemies for each co-op player after the first, in percent, from\n"
		"25 to 200." },
	{ "network.coop_enemies_multiplier", _config_integer, "2", "HALO_NET_COOP_ENEMIES_MULTIPLIER", _environment_value,
		_platform_all,
		"How many times larger each co-op enemy squad is, 2 to 32. Extra\n"
		"pickups stop at 8 times; extra vehicles grow by two thirds of one less\n"
		"than this, rounded down." },
	{ "network.share_profile", _config_boolean, "false", "HALO_NET_SHARE_PROFILE", _environment_value,
		_platform_all,
		"Show your Chupathingy player ID to other Chupathingy players over\n"
		"Delta." },
#if defined(HALO_GAME_BROWSER) && !defined(HALO_CONSOLE_NO_GUIDE)
	{ "network.share_presence", _config_boolean, "true", "HALO_NET_SHARE_PRESENCE", _environment_value,
		_platform_all,
		"Let your Delta profile show which game you're playing. While you play\n"
		"a Delta game, Fractum Halo tells the site which game, about once a\n"
		"minute. The site shows the game only to people you allow, and lets\n"
		"only those allowed to join see its invite. Nothing about other\n"
		"players is sent. \"Show when I'm playing\" on the site hides it too." },
#endif
#ifdef HALO_GAME_BROWSER
	{ "network.browser_url", _config_string, "\"https://stats.chupathingy.org\"", "HALO_NET_BROWSER", _environment_value,
		_platform_all | _platform_server,
		"The game list server. Leave it empty for none." },
	/* (port, this fork: usage_checkin.c) */
	{ "network.usage_stats", _config_boolean, "true", "HALO_USAGE_STATS", _environment_value,
		_platform_all | _platform_server,
		"Count this install in Fractum Halo's usage numbers: twice a day the\n"
		"game tells the fork's server that it is running, with a random ID made\n"
		"for this install, the version and the platform. false sends nothing." },
#if HALO_MCC
	{ "network.workshop_downloads", _config_string, "\"ask\"", "HALO_NET_WORKSHOP_DOWNLOADS", _environment_value,
		_platform_desktop,
		"Get a game's missing MCC Workshop map through your Steam when you join:\n"
		"\"ask\", \"always\" or \"never\"." },
	{ "network.workshop_downloads_limit_mb", _config_integer, "1024", "HALO_NET_WORKSHOP_DOWNLOADS_LIMIT_MB",
		_environment_value, _platform_desktop,
		"With network.workshop_downloads \"always\": the largest Workshop item, in MB,\n"
		"got without asking. A bigger one asks first." },
	{ "network.workshop_url", _config_string, "\"\"", "HALO_WORKSHOP_URL", _environment_value, _platform_desktop,
		"The list of MCC Workshop items the Delta Guide's Workshop shows (with\n"
		"MCC on this computer). Empty shows only the items Steam has installed." },
#endif
	{ "network.list_hosted_games", _config_boolean, "true", "HALO_NET_LIST_GAMES", _environment_value,
		_platform_all | _platform_server,
		"List the public games you host without a password on the game list,\n"
		"and send their carnage reports." },
	{ "network.report_hosted_games", _config_boolean, "true", "HALO_NET_REPORT_HOSTED", _environment_value,
		_platform_all | _platform_server,
		"Send the stats of games you host to the game list." },
	/* (ChupathingyCE's network.map_share and network.map_share_upload are this
	fork's (OpenCE's) above: its map sharing is the fork's, map_share.h) */
#endif
	/* (a console's reports of the games it joins too: port/console/reports) */
#if defined(HALO_GAME_BROWSER) || defined(HALO_CONSOLE_GAME_REPORTS)
	{ "network.report_joined_games", _config_boolean, "true", "HALO_NET_REPORT_GAMES", _environment_value,
		_platform_all | _platform_xbox,
		"Send the scores of internet games you join to the game list." },
#endif
#ifdef HALO_GAME_BROWSER
	{ "network.report_events", _config_boolean, "true", "HALO_NET_REPORT_EVENTS", _environment_value,
		_platform_all | _platform_server,
		"Delta Stats: record the games you host for the site's match pages." },
	{ "network.events_token", _config_string, "\"\"", "HALO_EVENTS_TOKEN", _environment_value,
		_platform_all | _platform_server,
		"A dedicated server's Delta Stats token, from the game list's operator." },
	{ "network.events_positions", _config_integer, "2", "HALO_EVENTS_POSITIONS", _environment_value,
		_platform_all | _platform_server,
		"Delta Stats: seconds between position samples, from 1 to 60. 0 for\n"
		"none." },
	{ "network.events_limit", _config_integer, "40000", "HALO_EVENTS_LIMIT", _environment_value,
		_platform_all | _platform_server,
		"Delta Stats: the most events kept for a game, from 64 to 200000." },
	{ "network.events_part_minutes", _config_integer, "30", "HALO_EVENTS_PART_MINUTES", _environment_value,
		_platform_all | _platform_server,
		"Delta Stats: send a long game in parts, one every this many minutes.\n"
		"0 sends it only at the end." },
	{ "network.events_folder", _config_string, "\"\"", "HALO_EVENTS_FOLDER", _environment_value,
		_platform_all | _platform_server,
		"Delta Stats: a folder to keep a copy of each batch sent. Leave it\n"
		"empty for none." },
#endif
#ifndef HALO_CONSOLE_NO_NETWORK_TEST
	{ "films.record", _config_boolean, "false", "HALO_FILMS_RECORD", _environment_value, _platform_all,
		"Record films of your last games in the films folder, beside your\n"
		"saves: split screen and games with bots for now. false records\n"
		"nothing. Read when Chupathingy starts." },
	{ "films.keep", _config_integer, "25", "HALO_FILMS_KEEP", _environment_value, _platform_all,
		"How many recorded films are kept. The oldest go first." },
#endif
	{ "network.opence_welcome", _config_boolean, "false", "HALO_NET_OPENCE_WELCOME", _environment_value,
		_platform_all,
		"In games you host, tell each OpenCE player once, in their chat, that\n"
		"this is a Chupathingy game. Chupathingy players never see it." },
	{ "network.service", _config_string, "\"delta\"", "HALO_NET_SERVICE", _environment_value, _platform_all,
		"Where the online services come from: sign-in, friends, the game list,\n"
		"matchmaking, stats and game files. \"delta\" is ours. \"ogh_live\" is\n"
		"OGH.Live, for the games it covers (Halo 2 and later); it isn't\n"
		"available yet. Halo always uses Delta." },
	{ "network.protocol", _config_string, "\"auto\"", "HALO_NET_PROTOCOL", _environment_value,
		_platform_all | _platform_server,
		"How to talk to other Chupathingy machines. \"auto\" uses Delta where it\n"
		"can and OpenCE otherwise. \"opence\" uses OpenCE only. \"delta\" is the\n"
		"same as \"auto\" for now." },
	{ "network.platform_limits", _config_string, "\"on\"", "HALO_NET_PLATFORM_LIMITS", _environment_value,
		_platform_all,
		"Delta hosts keep games to this platform's player limit: \"on\" or\n"
		"\"off\"." },
	{ "network.host_platform_limits", _config_boolean, "true", "HALO_NET_HOST_PLATFORM_LIMITS", _environment_value,
		_platform_all | _platform_server,
		"Games you host keep to their Delta players' platform limits. false is\n"
		"for testing." },
	{ "network.address", _config_string, "\"\"", "HALO_NET_ADDRESS", _environment_value, _platform_all | _platform_server,
		"This machine's IPv4 address for system link. Leave it empty to pick\n"
		"one." },
	{ "network.broadcast", _config_string, "\"\"", "HALO_NET_BROADCAST", _environment_value,
		_platform_all | _platform_server,
		"IPv4 addresses for system link announcements, separated by commas.\n"
		"Use it for a VPN. Leave it empty for the local network." },
	{ "network.brokers_file", _config_string, "\"brokers.txt\"",
		"HALO_NET_BROKERS_FILE", _environment_value, _platform_all | _platform_xbox | _platform_server,
		"The file of MQTT brokers that connect invites, one host:port per line,\n"
		"up to 4. Updates replace brokers.txt, so keep your own list under\n"
		"another name." },
	{ "network.public_address", _config_string, "\"\"", "HALO_NET_PUBLIC_ADDRESS", _environment_value,
		_platform_desktop,
		"Hosting: the internet address joiners reach this machine at, as\n"
		"host[:port] (the port: the one forwarded to network.tunnel_port), for a\n"
		"server behind a NAT with one forwarded port; offered first, its name\n"
		"looked up again every 5 minutes. Empty: what STUN and UPnP find." },
	{ "network.listings", _config_string, "\"both\"", "HALO_NET_LISTINGS", _environment_value, _platform_all,
		"What the server browser lists: \"both\" (dedicated servers from the\n"
		"master servers first, then the games players host, from the brokers),\n"
		"\"masters\" (the master servers' alone) or \"brokers\" (the brokers'\n"
		"alone)." },
	{ "network.masters_file", _config_string, "\"masters.txt\"", "HALO_NET_MASTERS_FILE", _environment_value,
		_platform_all,
		"The file of the master servers the server browser asks for dedicated\n"
		"servers, beside this file unless a full path: an https:// URL and its\n"
		"key (ed25519:<hex>) on each line, up to 4. None named (no file, or\n"
		"comments alone): the official masters, built in." },
	{ "network.link_share", _config_string, "\"when_needed\"", "HALO_NET_LINK_SHARE", _environment_value,
		_platform_all,
		"When the game shows a server the Discord account linked to it\n"
		"(Settings > Network Setup > Discord Account): \"when_needed\" (a server\n"
		"that asks, to let you in from a VPN), \"always\" or \"never\"." },
	{ "network.browser_source", _config_string, "\"all\"", "HALO_NET_BROWSER_SOURCE", _environment_value,
		_platform_all,
		"The server browser's games: \"all\" (ALL GAMES: the dedicated\n"
		"servers first, then the games players host), \"dedicated\" (the\n"
		"master servers' dedicated servers) or \"players\" (P2P GAMES: games\n"
		"players host). Its top-left tab changes it." },
	{ "network.browser_show_empty", _config_boolean, "true", "HALO_NET_BROWSER_SHOW_EMPTY", _environment_value,
		_platform_all,
		"The server browser lists games with no player (its Filters screen)." },
	{ "network.browser_show_full", _config_boolean, "true", "HALO_NET_BROWSER_SHOW_FULL", _environment_value,
		_platform_all,
		"The server browser lists full games (its Filters screen)." },
	{ "network.browser_maps", _config_string, "\"yes\"", "HALO_NET_BROWSER_MAPS", _environment_value, _platform_all,
		"The server browser lists games on maps this machine lacks: \"yes\", \"no\",\n"
		"or \"downloadable\" (those of a Custom Edition map its host shares)." },
	{ "network.browser_gametype", _config_string, "\"any\"", "HALO_NET_BROWSER_GAMETYPE", _environment_value,
		_platform_all,
		"The server browser lists games of one kind only: \"any\", \"ctf\",\n"
		"\"slayer\", \"oddball\", \"king\" or \"race\" (its Filters screen)." },
	{ "network.browser_sort", _config_string, "\"servers\"", "HALO_NET_BROWSER_SORT", _environment_value,
		_platform_all,
		"The server browser's order: \"servers\" (dedicated servers first, then by\n"
		"players), \"players\", \"name\", \"map\", \"type\" or \"locked\" (a password's\n"
		"first); \"-\" before one reverses it (\"-players\"). A column title sorts by\n"
		"it, and again the other way." },
	{ "network.stun_servers", _config_string, "\"stun.l.google.com:19302,stun.cloudflare.com:3478\"",
		"HALO_NET_STUN", _environment_value, _platform_all | _platform_xbox | _platform_server,
		"STUN servers that find this machine's internet address, as host:port,\n"
		"separated by commas." },
	{ "network.announce", _config_string, "\"latest\"", "HALO_NET_ANNOUNCE", _environment_value,
		_platform_all | _platform_server,
		"The OpenCE network version the games you host announce. \"latest\"\n"
		"follows the newest the signed legacy table proves, so OpenCE's newest\n"
		"players see your games. A number pins it, like 32 for a server meant\n"
		"for console players on older builds. A number the table does not allow\n"
		"for hosting is ignored, and \"latest\" is used." },
	{ "network.legacy_table", _config_string, "\"\"", "HALO_LEGACY_TABLE", _environment_value,
		_platform_all | _platform_server,
		"For testing only: an unsigned legacy table file that sets the OpenCE\n"
		"network versions (docs/delta.md). Leave it empty for none." },

	/* ---- launcher: the setup screen (launcher.c) */
	{ "launcher.show_at_start", _config_string, "\"when_needed\"", "HALO_LAUNCHER_SHOW", _environment_value,
		_platform_desktop,
		"When to show the setup screen before the game: \"when_needed\" or\n"
		"\"always\". \"when_needed\" shows it on the first start, when maps are\n"
		"missing, with --setup, or when you hold Shift or a controller's Back\n"
		"as Fractum Halo starts." },
#ifdef _WIN64
	{ "launcher.ark_renderer", _config_string, "\"ark_default\"", NULL, _environment_value, _platform_desktop,
		"Preferred Windows renderer for Ark games. Keep Ark's own setting or try Vulkan, Direct3D 11, Direct3D 12, OpenGL or bgfx OpenGL." },
	{ "launcher.ark_local_difficulty", _config_string, "\"normal\"", NULL, _environment_value, _platform_desktop,
		"Local starting difficulty for direct Halo 3 Preview campaign and ODST campaign or Firefight. Requires companion patch 8." },
	{ "launcher.ark_campaign_players", _config_string, "\"1\"", NULL, _environment_value, _platform_desktop,
		"Local players for direct MCC campaign missions, 1 to 4. Split screen requires Halo 3 Preview or the patched offline ODST component." },
	{ "launcher.odst_firefight_lives", _config_string, "\"7\"", "HALO_H3_SURVIVAL_LIVES", _environment_value, _platform_desktop,
		"ODST offline Firefight starting lives, 0 to 10. Zero means no spare lives." },
	{ "launcher.halo3_picture", _config_string, "\"classic\"", NULL, _environment_value, _platform_desktop,
		"Halo 3 and ODST. Native uses SMAA and 16x filtering. Super doubles each axis and preserves full-color sky gradients. Classic keeps Ark or shared settings." },
	{ "launcher.halo3_bloom", _config_string, "\"original\"", NULL, _environment_value, _platform_desktop,
		"Halo 3 and ODST bloom intensity on launch. Original, half or off." },
	{ "launcher.halo3_exposure", _config_string, "\"auto\"", NULL, _environment_value, _platform_desktop,
		"Halo 3 and ODST exposure on launch. Auto adapts to the scene. Level uses the map's baked exposure." },
	{ "launcher.halo3_center_reticle", _config_boolean, "false", NULL, _environment_value, _platform_desktop,
		"Center the Halo 3 reticle in unzoomed first person on foot. Off keeps the original lowered aim." },
	{ "launcher.odst_flat_visor", _config_boolean, "false", NULL, _environment_value, _platform_desktop,
		"Use a flat ODST visor with a centered unzoomed sight. Off keeps the original curved visor and lowered aim." },
	{ "launcher.halo2_stable", _config_boolean, "true", NULL, _environment_value, _platform_desktop,
		"Use the installed Halo 2 stable network build for Play and Join by IP. Off selects Nightly. Preview takes precedence." },
	{ "launcher.ark_preview", _config_boolean, "false", NULL, _environment_value, _platform_desktop,
		"Use the experimental Halo 2 and Halo 3 build on the next launch. Preview keeps separate saves for each title. Off uses the official Ark nightly." },
	{ "launcher.halo2_rukus", _config_boolean, "false", NULL, _environment_value, _platform_desktop,
		"Use Rukus rigid vehicle hulls in Halo 2 Preview. Classic by default. The host determines vehicle physics online." },
	{ "launcher.halo3_basic_menus", _config_boolean, "false", NULL, _environment_value, _platform_desktop,
		"Use compact MCC menus in Halo 3 Preview even with Xbox 360 files. Auto uses original menus when available." },
	{ "launcher.halo2_extended_menu", _config_boolean, "false", "HALO_H2_EXTENDED_MENU", _environment_value, _platform_desktop,
		"Show experimental Campaign, Split Screen and System Link in the Halo 2 companion." },
	{ "launcher.halo2_all_levels", _config_boolean, "true", "HALO_H2_ALL_LEVELS", _environment_value, _platform_desktop,
		"Show all Halo 2 campaign missions. Turn off to list missions through the next unlocked level. Saved progress is unchanged." },
	{ "launcher.halo2_shadows", _config_string, "\"ark_default\"", NULL, _environment_value, _platform_desktop,
		"Halo 2 object shadows. Keep Ark's setting, use full sun shadows, basic lightmap shadows (cheap) or turn them off." },
	{ "launcher.halo2_materials", _config_string, "\"ark_default\"", NULL, _environment_value, _platform_desktop,
		"Halo 2 surface detail. Keep Ark's setting, use full materials or basic shading (cheap)." },
	{ "launcher.share_ark_settings", _config_boolean, "false", "HALO_SHARE_ARK_SETTINGS", _environment_value, _platform_desktop,
		"Use chosen Forerunner display, sound, mouse and gyro preferences in Ark for this run." },
#endif
	{ "launcher.hold_to_open", _config_boolean, "true", "HALO_LAUNCHER_HOLD", _environment_value, _platform_desktop,
		"Holding Shift or a controller's Back (View) button while Fractum Halo\n"
		"starts opens the setup screen." },
	{ "launcher.menu_entry", _config_boolean, "true", "HALO_LAUNCHER_MENU_ENTRY", _environment_value, _platform_desktop,
		"SETUP in the menus' settings, which starts Chupathingy again on the\n"
		"setup screen. false leaves it out." },
	{ "launcher.mode", _config_string, "\"ask\"", "HALO_LAUNCHER_MODE", _environment_value, _platform_desktop,
		"How Forerunner starts when there is more than one way to play, like a\n"
		"map pack with its own menus. \"ask\" lets you pick on the setup screen\n"
		"each time. Or the way to start in: \"vanilla\", or a pack's id like\n"
		"\"cex\" for Halo CE+ Xbox. The --play and --mode <id> options skip the\n"
		"question." },
	{ "launcher.game_list", _config_string, "\"list\"", "HALO_LAUNCHER_GAME_LIST", _environment_value,
		_platform_desktop,
		"How the setup screen's PLAY shows the ways to play: \"list\" (rows) or\n"
		"\"shelf\" (a banner for the one picked, and a row of banners for the\n"
		"rest). A picture of your own for a banner: banners/<id>.png (or\n"
		".jpg, and <id>_hero for the wide one) in the game data folder." },
	{ "launcher.mode_choice", _config_string, "\"ask\"", "HALO_LAUNCHER_MODE_CHOICE", _environment_value,
		_platform_desktop,
		"What to do when there is more than one way to play, like a map pack\n"
		"with its own menus. \"ask\" lets you pick on the setup screen each\n"
		"time. \"default\" starts in launcher.default_mode. The --play and\n"
		"--mode <id> options skip the question." },
	{ "launcher.default_mode", _config_string, "\"vanilla\"", "HALO_LAUNCHER_DEFAULT_MODE", _environment_value,
		_platform_desktop,
		"The way to play when launcher.mode_choice is \"default\": \"vanilla\",\n"
		"or a pack's id like \"cex\" for Halo CE+." },

#ifndef HALO_CONSOLE_NO_UPDATER
	/* ---- update */
	{ "update.auto", _config_boolean, "true", "HALO_UPDATE_AUTO", _environment_value, _platform_all,
		"Check for a new version when Fractum Halo starts." },
	{ "update.channel", _config_string, UPDATE_CHANNEL_DEFAULT, "HALO_UPDATE_CHANNEL", _environment_value,
		_platform_desktop | _platform_android,
		"Which builds to update to: \"release\", \"testing\" or \"nightly\".\n"
		"Testing gets new features first, and may have bugs. Nightly is built\n"
		"every night and gets them earlier still. Each also gets the more\n"
		"stable builds. Going back to \"release\" waits for the next release\n"
		"newer than the build you have." },
#if defined(_WIN32) && !defined(HALO_64BIT)
	{ "update.offer_64bit", _config_boolean, "true", "HALO_UPDATE_OFFER_64BIT", _environment_value, _platform_windows,
		"On 64-bit Windows, offer to switch this 32-bit build to the 64-bit\n"
		"one. Set to false when you say Keep 32-bit." },
#endif
#endif

#ifndef HALO_CONSOLE_NO_DISCORD
	/* ---- discord (the project's Discord application, "Chupathingy") */
	{ "discord.presence", _config_string, "\"full\"", "HALO_DISCORD_PRESENCE", _environment_value,
		_platform_desktop,
		"What Discord shows: \"full\", \"minimal\" or \"off\"." },
	{ "discord.show_server_name", _config_boolean, "true", "HALO_DISCORD_SHOW_SERVER_NAME", _environment_value,
		_platform_desktop,
		"Show the network game's name on Discord." },
	{ "discord.show_join", _config_boolean, "true", "HALO_DISCORD_SHOW_JOIN", _environment_value,
		_platform_desktop,
		"Let Discord friends join the public game you host (Join and Ask to Join)." },
	{ "discord.accept_join_requests", _config_boolean, "false", "HALO_DISCORD_ACCEPT_JOIN_REQUESTS",
		_environment_value, _platform_desktop,
		"Accept every Ask to Join on Discord for the public game you host." },
	{ "discord.register_launch", _config_boolean, "true", "HALO_DISCORD_REGISTER_LAUNCH", _environment_value,
		_platform_desktop,
		"Tell Discord how to start Fractum Halo, so friends can Join you from it." },
	{ "discord.application_id", _config_string, "\"1560397272166957136\"", "HALO_DISCORD_APPLICATION",
		_environment_value, _platform_desktop,
		"The Discord application Fractum Halo shows as. Leave it empty for none." },
#endif

	/* ---- maps: this fork's map downloads (BitTorrent, then the archives) */
	{ "maps.torrents", _config_boolean, "true", "HALO_MAP_TORRENTS", _environment_value, _platform_all,
		"Download a Custom Edition map this machine lacks when joining a game\n"
		"on it, from other players and seed boxes (BitTorrent), when the index\n"
		"of the maps' torrents (torrent_index) has it; false never downloads." },
	{ "maps.download_screen", _config_boolean, "true", "HALO_MAP_DOWNLOAD_SCREEN", _environment_value,
		_platform_all,
		"While a map downloads before its game is joined, show Halo's loading\n"
		"screen over the menus, its light sweeping across as the map comes (B\n"
		"stops the download); false leaves the menus up, their status line\n"
		"saying how the download goes." },
	{ "maps.seed", _config_string, "\"host\"", "HALO_MAP_SEED", _environment_value, _platform_all,
		"Seed the Custom Edition map this machine's network game is on, for\n"
		"the players joining it: \"host\" while hosting, \"all\" also while\n"
		"joined, \"off\" never." },
	{ "maps.upload_limit", _config_integer, "512", "HALO_MAP_UPLOAD_LIMIT", _environment_value, _platform_all,
		"The most the seeding sends, in KB a second, however many players are\n"
		"downloading, so that the game's own traffic comes first; 0 for no\n"
		"limit." },
	{ "maps.download_limit", _config_integer, "0", "HALO_MAP_DOWNLOAD_LIMIT", _environment_value, _platform_all,
		"The most a map download takes, in KB a second; 0 for no limit." },
	{ "maps.torrent_port", _config_integer, "0", "HALO_MAP_TORRENT_PORT", _environment_value, _platform_all,
		"The TCP port other players' downloads connect to, and the UDP port\n"
		"the DHT uses; 0 picks one. A fixed one can be forwarded on the\n"
		"router, so that players behind other routers can reach this machine." },
	{ "maps.dht", _config_boolean, "true", "HALO_MAP_DHT", _environment_value, _platform_all,
		"Find a map's peers through the DHT (the mainline one, no server of\n"
		"this project's); false finds them only through the trackers." },
	{ "maps.trackers", _config_string,
		"\"udp://halovps.fractumseraph.net:6969/announce,http://halovps.fractumseraph.net:6969/announce\"",
		"HALO_MAP_TRACKERS", _environment_value, _platform_all,
		"Comma-separated trackers every map's torrent is announced to\n"
		"(udp://host:port/announce or http://host/announce); empty for none.\n"
		"The default is the map archive's own (docs/map_torrents.md)." },
	{ "maps.web_seeds", _config_string, "\"http://halomaps.fractumseraph.net/maps/\"", "HALO_MAP_WEB_SEEDS",
		_environment_value, _platform_all,
		"Comma-separated http:// URLs of folders holding the maps' files under\n"
		"their names, which a download also takes pieces from; empty for none.\n"
		"The default is the map archive's own (docs/map_torrents.md)." },
	{ "maps.archives", _config_string, "\"halonet,halomaps\"", "HALO_MAP_ARCHIVES", _environment_value,
		_platform_desktop,
		"The community's map archives a map is taken from when BitTorrent does\n"
		"not give it, out of the zip the index names for it, in this order:\n"
		"halonet (maps.halonet.net), halomaps (halomaps.org); empty for none\n"
		"(docs/map_torrents.md)." },
	{ "maps.torrent_index", _config_string, "\"map_torrents.txt\"", "HALO_MAP_TORRENT_INDEX", _environment_value,
		_platform_all,
		"The index of the maps' torrents (tools/map_torrents.py), beside this\n"
		"file unless a full path: port/assets/network/map_torrents.txt, which\n"
		"the builds put there." },
	{ "maps.index_url", _config_string,
		"\"https://raw.githubusercontent.com/FractumSeraph/OpenCE/map-index/map_torrents.txt\"", "HALO_MAP_INDEX_URL",
		_environment_value, _platform_all,
		"Comma-separated https:// URLs of the approved map list as published\n"
		"(each with its signature at <url>.sig), looked at when the game starts\n"
		"and every hour: a list signed with the fork's key and newer than\n"
		"torrent_index's is used in its place (and cached), so that maps\n"
		"approved since this build are downloaded too; empty for none\n"
		"(docs/map_torrents.md)." },
	/* ---- crash_reports */
	{ "crash_reports.upload", _config_string, "\"ask\"", "HALO_CRASH_REPORTS", _environment_value, _platform_desktop,
		"Send a report of each crash to the developers, through network.browser_url\n"
		"(port/linux/src/crash_report.h: the build, where it crashed, the end of the\n"
		"log without IP addresses, and on Windows a minidump): \"yes\" sends them\n"
		"automatically, \"no\" never does, \"ask\" (Forerunner's default) asks after the next crash\n"
		"and writes the answer here." },

	/* ---- server: OpenCE's dedicated server (halo --server) */
	{ "server.enabled", _config_boolean, "false", "HALO_SERVER", _environment_set_is_true, _platform_server,
		"Run as a dedicated server (as halo --server does): host games with no\n"
		"window, sound or player of its own, one after another from\n"
		"server.rotation (docs/dedicated_server.md)." },
	{ "server.name", _config_string, "\"OpenCE Server\"", "HALO_SERVER_NAME", _environment_value, _platform_server,
		"The game's name in the lobby and the server browser: 15 characters of\n"
		"printable ASCII." },
	{ "server.max_players", _config_integer, "16", "HALO_SERVER_MAX_PLAYERS", _environment_value, _platform_server,
		"The most players (2 to 127)." },
	{ "server.min_players", _config_integer, "1", "HALO_SERVER_MIN_PLAYERS", _environment_value, _platform_server,
		"Players in the lobby before it counts down to a game (1 to 16)." },
	{ "server.password", _config_string, "\"\"", "HALO_SERVER_PASSWORD", _environment_value, _platform_server,
		"The password the server browser asks for (the invite link still joins);\n"
		"empty for none. Never logged." },
	{ "server.public", _config_boolean, "true", "HALO_SERVER_PUBLIC", _environment_value, _platform_server,
		"List the server in everyone's server browser (on the master servers,\n"
		"with network.online); false: joined by its invite link and on the LAN." },
	{ "server.rotation", _config_string, "\"bloodgulch:ctf, sidewinder:team_slayer, prisoner:slayer\"",
		"HALO_SERVER_ROTATION", _environment_value, _platform_server,
		"The games played one after another: map[:gametype[+rule=value...]],\n"
		"separated by commas, 64 at most. A map is a multiplayer map's name\n"
		"(bloodgulch), custom_maps\\<name> or a level's path; a gametype a\n"
		"built-in's name (slayer, team_slayer, ctf...), an OpenCE gametype's\n"
		"(swat...), a gametypes/<name>.toml or file=<saved gametype>.\n"
		"For campaign missions use a10:coop or a10:coop+difficulty=easy." },
	{ "server.rotation_fallback", _config_boolean, "false", "HALO_SERVER_ROTATION_FALLBACK", _environment_value,
		_platform_server,
		"With no playable rotation entry, play bloodgulch:slayer rather than\n"
		"stop (exit code 3)." },
	{ "server.lobby_seconds", _config_integer, "15", "HALO_SERVER_LOBBY_SECONDS", _environment_value,
		_platform_server,
		"Seconds the lobby counts down once min_players are in (0 to 300; 0\n"
		"starts at once)." },
	{ "server.postgame_seconds", _config_integer, "12", "HALO_SERVER_POSTGAME_SECONDS", _environment_value,
		_platform_server,
		"Seconds the scores show after a game (0 to 300)." },
	{ "server.empty_seconds", _config_integer, "30", "HALO_SERVER_EMPTY_SECONDS", _environment_value,
		_platform_server,
		"Seconds a game nobody is in goes on before it ends (0: never). A game\n"
		"whose last player leaves ends at once, as the game ends it." },
	{ "server.idle_minutes", _config_integer, "0", "HALO_SERVER_IDLE_MINUTES", _environment_value, _platform_server,
		"Minutes a game goes on with no score before it ends (0: never)." },
	{ "server.team_start", _config_string, "\"one\"", "HALO_SERVER_TEAM_START", _environment_value, _platform_server,
		"A team game: \"one\" starts with one team's players (the next joiners\n"
		"balance), \"both\" waits for a player on each team, \"skip\" skips team\n"
		"games while one player waits." },
	{ "server.team_switch", _config_boolean, "true", "HALO_SERVER_TEAM_SWITCH", _environment_value,
		_platform_server,
		"A player in a team game may say \"!switch\" (or \"!team\") in the chat to\n"
		"change teams: not in Infection, and with the gametype's auto team\n"
		"balance only to the smaller team." },
	{ "server.team_switch_cooldown_seconds", _config_integer, "30", "HALO_SERVER_TEAM_SWITCH_COOLDOWN_SECONDS",
		_environment_value, _platform_server,
		"Seconds a player waits after a !switch before another (0 to 3600)." },
	{ "server.motd", _config_string, "\"\"", "HALO_SERVER_MOTD", _environment_value, _platform_server,
		"A notice each machine is shown as it joins (127 characters); empty for\n"
		"none." },
	{ "server.frame_rate", _config_integer, "60", "HALO_SERVER_FRAME_RATE", _environment_value, _platform_server,
		"Frames a second (30 to 120); the game's ticks stay 30 a second. A\n"
		"server with no other machine runs 10." },
	{ "server.console", _config_boolean, "true", "HALO_SERVER_CONSOLE", _environment_value, _platform_server,
		"Take commands from the standard input." },
	{ "server.console_exit_on_eof", _config_boolean, "false", "HALO_SERVER_CONSOLE_EXIT_ON_EOF", _environment_value,
		_platform_server,
		"Stop when the standard input ends; false goes on (a panel may close\n"
		"it)." },
	{ "server.init_file", _config_string, "\"init.txt\"", "HALO_SERVER_INIT_FILE", _environment_value,
		_platform_server,
		"Commands run once at the start, one a line: in the data folder unless a\n"
		"full path; empty for none." },
	{ "server.web_port", _config_integer, "8080", "HALO_SERVER_WEB_PORT", _environment_value, _platform_server,
		"The TCP port of the web page, its API and the remote console (RCON);\n"
		"0 for none." },
	{ "server.web_bind", _config_string, "\"127.0.0.1\"", "HALO_SERVER_WEB_BIND", _environment_value,
		_platform_server,
		"The address the web port listens on. Any but 127.0.0.1 needs\n"
		"web_password (behind a reverse proxy with TLS)." },
	{ "server.web_password", _config_string, "\"\"", "HALO_SERVER_WEB_PASSWORD", _environment_value,
		_platform_server,
		"The web page's admin password (8 characters or more). Empty: one is\n"
		"made at the first start, printed once and written here." },
	{ "server.web_owner_password", _config_string, "\"\"", "HALO_SERVER_WEB_OWNER_PASSWORD", _environment_value,
		_platform_server,
		"A password with the owner role (quit, sv_restart, sv_stop, the owner's\n"
		"settings, the game's console), for a supervisor on this machine: it\n"
		"signs in from 127.0.0.0/8 alone. 8 characters or more; empty for none." },
	{ "server.web_moderator_password", _config_string, "\"\"", "HALO_SERVER_WEB_MODERATOR_PASSWORD",
		_environment_value, _platform_server,
		"A second password, with the moderator role (kick, mute, say, the next\n"
		"map, bans of a day at most); empty for none." },
	{ "server.web_viewer_password", _config_string, "\"\"", "HALO_SERVER_WEB_VIEWER_PASSWORD", _environment_value,
		_platform_server,
		"A password with the viewer role (the status, the players, the log: no\n"
		"changes); empty for none." },
	{ "server.web_ui", _config_boolean, "true", "HALO_SERVER_WEB_UI", _environment_value, _platform_server,
		"Serve the admin page on the web port; false: its API and RCON only." },
	{ "server.web_trusted_proxy", _config_string, "\"\"", "HALO_SERVER_WEB_TRUSTED_PROXY", _environment_value,
		_platform_server,
		"The address of a reverse proxy in front of the web port, whose\n"
		"X-Forwarded-For (its last entry, the proxy's), -Host and -Proto are\n"
		"believed; empty for none." },
	{ "server.metrics", _config_boolean, "true", "HALO_SERVER_METRICS", _environment_value, _platform_server,
		"Serve /metrics (Prometheus) on the web port without a password." },
	{ "server.log_format", _config_string, "\"text\"", "HALO_SERVER_LOG_FORMAT", _environment_value,
		_platform_server,
		"The standard output's lines: \"text\" or \"json\"." },
	{ "server.log_addresses", _config_boolean, "false", "HALO_SERVER_LOG_ADDRESSES", _environment_value,
		_platform_server,
		"Players' internet addresses and hardware ids in the log, the events and\n"
		"the API for every role (the owner's console has them always)." },
	{ "server.log_debug_echo", _config_boolean, "false", "HALO_SERVER_LOG_DEBUG_ECHO", _environment_value,
		_platform_server,
		"Also write debug.txt's lines to the standard error." },
	{ "server.status_file", _config_string, "\"\"", "HALO_SERVER_STATUS_FILE", _environment_value,
		_platform_server,
		"A file the status (as /api/status) is written to every 2 seconds, for a\n"
		"panel without HTTP; empty for none." },
	{ "server.auto_update", _config_string, "\"install\"", "HALO_SERVER_AUTO_UPDATE", _environment_value,
		_platform_server,
		"\"install\" installs a newer release at once, on a thread of its own,\n"
		"and stops (exit code 5) to be started again: once the server has been\n"
		"empty for 10 minutes, or, for a new network version, once the game\n"
		"being played is over (server.update_game_minutes at most). \"check\"\n"
		"logs a newer release; \"off\" looks for none. A server whose files it\n"
		"may not write (a container's image) is \"check\"." },
	{ "server.update_check_minutes", _config_integer, "30", "HALO_SERVER_UPDATE_CHECK_MINUTES", _environment_value,
		_platform_server,
		"Minutes between looks for a newer release, with server.auto_update\n"
		"(5 to 1440; a tenth either way at random)." },
	{ "server.update_game_minutes", _config_integer, "30", "HALO_SERVER_UPDATE_GAME_MINUTES", _environment_value,
		_platform_server,
		"A new network version installed: the minutes a game may go on before\n"
		"it is ended (its scores and postgame shown) and the server restarts\n"
		"(0: it waits for the game's end)." },
	{ "server.upnp", _config_boolean, "false", "HALO_SERVER_UPNP", _environment_value, _platform_server,
		"Ask the router (UPnP) to forward the tunnel's port (network.allow_upnp,\n"
		"for a server at home)." },
	{ "server.coop_difficulty", _config_string, "\"normal\"", "HALO_SERVER_COOP_DIFFICULTY", _environment_value,
		_platform_server,
		"Default for <level>:coop without +difficulty. Choose \"easy\", \"normal\",\n"
		"\"hard\" or \"impossible\"." },
	{ "server.list_on_brokers", _config_boolean, "false", "HALO_SERVER_LIST_ON_BROKERS", _environment_value,
		_platform_server,
		"Also list the server among the games players host (through the\n"
		"signalling brokers), for server browsers with no master server." },
	{ "server.master_publish", _config_boolean, "true", "HALO_SERVER_MASTER_PUBLISH", _environment_value,
		_platform_server,
		"Publish a public server to the official master servers, signed with\n"
		"the publisher key (publisher_key_file)." },
	{ "server.masters_file", _config_string, "\"masters.txt\"", "HALO_SERVER_MASTERS_FILE", _environment_value,
		_platform_server,
		"The master servers published to, beside this file unless a full path:\n"
		"an https:// URL and its key (ed25519:<hex>) on each line. None named:\n"
		"the official masters, built in." },
	{ "server.publisher_key_file", _config_string, "\"publisher.key\"", "HALO_SERVER_PUBLISHER_KEY_FILE",
		_environment_value, _platform_server,
		"The operator's Ed25519 key for the master servers (halo --server\n"
		"--keygen makes it), beside this file unless a full path.\n"
		"HALO_SERVER_PUBLISHER_KEY holds the key itself for containers." },
	{ "server.instance", _config_string, "\"\"", "HALO_SERVER_INSTANCE", _environment_value, _platform_server,
		"A short name telling this server from the operator's others on the\n"
		"master servers (letters, digits, - and _); empty: from server.name." },
	{ "server.region", _config_string, "\"\"", "HALO_SERVER_REGION", _environment_value, _platform_server,
		"A region shown in the server browser (eu, na-east...): 16 characters;\n"
		"empty for none." },
	{ "server.chat_filter", _config_string, "\"off\"", "HALO_SERVER_CHAT_FILTER", _environment_value, _platform_server,
		"The words the server keeps out of its chat and its players' names\n"
		"(streamer mode's list, by chat_filter_slurs, _swearing and _insults):\n"
		"\"off\"; \"censor\", a line's words shown as stars; \"block\", a line\n"
		"with them refused (its sender is told why) and a player whose name has\n"
		"them refused at the door. Links are network.text_chat's." },
	{ "server.chat_filter_slurs", _config_string, "\"mild\"", "HALO_SERVER_CHAT_FILTER_SLURS", _environment_value,
		_platform_server,
		"With server.chat_filter, the slurs (race, sexuality, gender, disability)\n"
		"kept out: \"off\", \"severe\" (the worst), \"strong\" or \"mild\" (all)." },
	{ "server.chat_filter_swearing", _config_string, "\"off\"", "HALO_SERVER_CHAT_FILTER_SWEARING",
		_environment_value, _platform_server,
		"With server.chat_filter, the swearing and sexual words kept out: \"off\",\n"
		"\"severe\", \"strong\" or \"mild\" (all)." },
	{ "server.chat_filter_insults", _config_string, "\"off\"", "HALO_SERVER_CHAT_FILTER_INSULTS",
		_environment_value, _platform_server,
		"With server.chat_filter, the insults that are not slurs kept out: \"off\",\n"
		"\"severe\", \"strong\" or \"mild\" (all)." },
	{ "server.master_publish_address", _config_boolean, "false", "HALO_SERVER_MASTER_PUBLISH_ADDRESS",
		_environment_value, _platform_server,
		"Let the master servers give this server's address to players; false:\n"
		"only their reachability probe uses it." },
	{ "server.vpn_policy", _config_string, "\"link\"", "HALO_SERVER_VPN_POLICY", _environment_value, _platform_server,
		"Machines joining from the address of a VPN, a Tor exit or a datacenter\n"
		"(the master servers' netlist): \"link\", refused unless the player shows\n"
		"a Discord account linked at a master server this server publishes to;\n"
		"\"block\", refused; \"off\", let in." },
	{ "server.vpn_fail", _config_string, "\"open\"", "HALO_SERVER_VPN_FAIL", _environment_value, _platform_server,
		"Until a netlist is held: \"open\" lets every machine in, \"closed\"\n"
		"refuses those from the internet as server.vpn_policy \"block\" would." },
	{ "server.vpn_list", _config_string, "\"\"", "HALO_SERVER_VPN_LIST", _environment_value, _platform_server,
		"A netlist file checked besides the master servers' (beside this file\n"
		"unless a full path): for a server that publishes nowhere, or a test.\n"
		"Read at the start and by sv_reload." },
	{ "server.vpn_check_lan", _config_boolean, "false", "HALO_SERVER_VPN_CHECK_LAN", _environment_value,
		_platform_server,
		"Check the LAN's machines' addresses against the netlist too (tests)." },
	{ "server.link_min_age_days", _config_integer, "365", "HALO_SERVER_LINK_MIN_AGE_DAYS", _environment_value,
		_platform_server,
		"A machine joining over a VPN with a linked Discord account is refused\n"
		"when the account is younger than this many days (0: any age)." },
	{ "server.link_one_seat", _config_boolean, "true", "HALO_SERVER_LINK_ONE_SEAT", _environment_value,
		_platform_server,
		"Refuse a second machine of a linked Discord account already in the game." },
	{ "server.max_machines_per_address", _config_integer, "0", "HALO_SERVER_MAX_MACHINES_PER_ADDRESS",
		_environment_value, _platform_server,
		"The most machines that play from one address (an internet play peer's\n"
		"real one); one more is refused (0: no limit). Households, LAN cafes\n"
		"and mobile carriers share one address among many players." },
	{ "server.afk_kick_minutes", _config_integer, "5", "HALO_SERVER_AFK_KICK_MINUTES", _environment_value,
		_platform_server,
		"Minutes a player may stand idle in a game (no move, look or button)\n"
		"before the server kicks them, told a minute before (0: never). The\n"
		"lobby, the postgame, cutscenes and waiting to respawn do not count." },
	{ "server.afk_kick_when_full", _config_boolean, "false", "HALO_SERVER_AFK_KICK_WHEN_FULL", _environment_value,
		_platform_server,
		"Kick idle players only when the server is full, after\n"
		"server.afk_kick_full_minutes (server.afk_kick_minutes is not used)." },
	{ "server.afk_kick_full_minutes", _config_integer, "3", "HALO_SERVER_AFK_KICK_FULL_MINUTES", _environment_value,
		_platform_server,
		"With server.afk_kick_when_full, the minutes a player may stand idle while\n"
		"the server is full (told a minute before)." },
	{ "server.coop_bsp_switch", _config_string, "\"majority\"", "HALO_SERVER_COOP_BSP_SWITCH", _environment_value,
		_platform_server,
		"A co-op game's loading zones: \"majority\", a zone switches the level's\n"
		"part only once more than half of the living players who are not idle\n"
		"stand in zones to the same part (the others are told how many more it\n"
		"needs); \"anyone\", any player's crossing brings everyone. The\n"
		"mission's own switches are never held." },
	{ "server.coop_bsp_switch_cooldown_seconds", _config_integer, "15", "HALO_SERVER_COOP_BSP_SWITCH_COOLDOWN_SECONDS",
		_environment_value, _platform_server,
		"Seconds after a co-op loading zone switched the level's part before\n"
		"another may (0 to 300)." },
	{ "server.vehicle_riding_override_gametype", _config_boolean, "false", "HALO_SERVER_VEHICLE_RIDING_OVERRIDE_GAMETYPE",
		_environment_value, _platform_server,
		"True: on a dedicated server, turns the gametype's riding override\n"
		"off, so multiplayer uses network.vehicle_riding. A map's own choice\n"
		"still wins. Changes count from the next map." },
	{ "server.enemy_vehicle_entry", _config_boolean, "false", "HALO_SERVER_ENEMY_VEHICLE_ENTRY",
		_environment_value, _platform_server,
		"Allow players to enter empty seats in vehicles occupied by opponents\n"
		"when server.enemy_vehicle_entry_override_gametype is true." },
	{ "server.enemy_vehicle_entry_override_gametype", _config_boolean, "false",
		"HALO_SERVER_ENEMY_VEHICLE_ENTRY_OVERRIDE_GAMETYPE", _environment_value, _platform_server,
		"Use server.enemy_vehicle_entry in place of the gametype's ENEMY\n"
		"VEHICLE ENTRY rule in multiplayer. Changes count from the next map." },
	{ "server.map_vote", _config_boolean, "false", "HALO_SERVER_MAP_VOTE", _environment_value, _platform_server,
		"As the lobby opens after a game, the players vote for the next among\n"
		"server.map_vote_choices entries of the rotation picked at random (not\n"
		"the one just played); the rotation goes on after the winner." },
	{ "server.map_vote_choices", _config_integer, "4", "HALO_SERVER_MAP_VOTE_CHOICES", _environment_value,
		_platform_server,
		"The entries a map vote offers (2 to 8)." },
	{ "server.map_vote_seconds", _config_integer, "20", "HALO_SERVER_MAP_VOTE_SECONDS", _environment_value,
		_platform_server,
		"How long a map vote runs (5 to 120 seconds); it ends sooner once every\n"
		"player has voted." },

	/* ---- streamer */
	{ "streamer.enabled", _config_boolean, "false", "HALO_STREAMER_MODE", _environment_value, _platform_all,
		"Hide offensive words in names and text from other players, maps and mods\n"
		"as stars, at the levels below (Settings > Online > Streamer Mode)." },
	{ "streamer.slurs", _config_string, "\"mild\"", "HALO_STREAMER_SLURS", _environment_value, _platform_all,
		"With streamer.enabled, the slurs (race, sexuality, gender, disability)\n"
		"hidden: \"off\", \"severe\", \"strong\" (and severe) or \"mild\" (all)." },
	{ "streamer.swearing", _config_string, "\"strong\"", "HALO_STREAMER_SWEARING", _environment_value, _platform_all,
		"With streamer.enabled, the swearing and sexual words hidden: \"off\",\n"
		"\"severe\", \"strong\" (and severe) or \"mild\" (all)." },
	{ "streamer.insults", _config_string, "\"off\"", "HALO_STREAMER_INSULTS", _environment_value, _platform_all,
		"With streamer.enabled, the insults that are not slurs hidden: \"off\",\n"
		"\"severe\", \"strong\" (and severe) or \"mild\" (all)." },

	/* ---- paths */
	{ "paths.data", _config_string, "\"\"", "HALO_DATA_ROOT", _environment_value, _platform_desktop | _platform_server,
		DATA_ROOT_HELP },
	{ "paths.saves", _config_string, "\"\"", "HALO_SAVE_ROOT", _environment_value, _platform_desktop | _platform_server,
		"Where saved games and profiles go; empty for the usual place\n"
		"(~/.local/share/fractum-halo, or %APPDATA%\\FractumHalo on Windows)." },
	{ "paths.custom_edition", _config_string, "\"\"", "HALO_CUSTOM_EDITION_ROOT", _environment_value, _platform_desktop,
		"A folder of Custom Edition maps, or a Halo Custom Edition install\n"
		"(its maps folder), looked in after maps_ce and custom_maps for\n"
		"Custom Edition maps and their bitmaps.map, sounds.map and loc.map\n"
		"(game.custom_edition); empty for none (OpenCE's setting)." },
	{ "paths.logs", _config_string, "\"\"", "HALO_LOG_ROOT", _environment_value, _platform_desktop | _platform_server,
		"Where logs, crash reports, bans.txt and cheaters.txt go; empty for\n"
		"logs/ beside maps, or in paths.saves when that is set (bans.txt and\n"
		"cheaters.txt then in the data folder). Lets the data folder be\n"
		"read-only (a dedicated server's maps mounted so)." },
	{ "paths.cache", _config_string, "\"\"", "HALO_CACHE_ROOT", _environment_value, _platform_desktop | _platform_server,
		"Where Fractum Halo keeps its cache. Leave it empty for cache/ in the\n"
		"save folder." },
	{ "paths.custom_maps", _config_string, "\"\"", "HALO_CUSTOM_MAPS_ROOT", _environment_value, _platform_desktop,
		"The custom_maps folder (Custom Edition maps, and their bitmaps.map,\n"
		"sounds.map and loc.map); empty for the one in the data folder." },
#if HALO_MCC
	{ "paths.steam", _config_string, "\"\"", "HALO_STEAM_ROOT", _environment_value, _platform_desktop,
		"A Steam folder (or Steam library) to check first for subscribed Halo CE\n"
		"Workshop items. Empty uses automatic discovery: Windows registry, Linux\n"
		"Steam/XDG hints, macOS's Steam folder, usual folders and their libraries. Windows paths use single\n"
		"quotes: 'D:\\Steam'." },
	{ "paths.steamcmd", _config_string, "\"\"", "HALO_STEAMCMD", _environment_value, _platform_desktop,
		"steamcmd, for the Workshop on macOS and Linux. Empty looks in the PATH and the\n"
		"usual places." },
	{ "paths.steam_downloads", _config_string, "\"\"", "HALO_STEAM_DOWNLOADS", _environment_value, _platform_desktop,
		"Where the game puts the Workshop items it downloads, and MCC's Halo CE files.\n"
		"Empty is steam/ in the data folder. Use a big drive for MCC's files." },
	{ "paths.steam_api", _config_string, "\"\"", "HALO_STEAM_API", _environment_value, _platform_desktop,
		"A steam_api library for the Workshop to use. Empty uses MCC's own on Windows." },
#endif

	/* ---- data */
	{ "data.download_url", _config_string, "\"https://halo.fractumseraph.net/assets/maps/\"", "HALO_DATA_DOWNLOAD_URL",
		_environment_value, _platform_desktop,
		"Where the first start offers to download the maps folder from, when\n"
		"there is none: an https:// folder holding its files and maps.txt (the\n"
		"files' names and sizes, a line each; services/selfhost's\n"
		"assets/maps/). Empty offers only an Xbox disc image." },

#ifdef HALO_SWITCH_CONSOLE
	/* ---- performance (the Switch host's: port/switch/host/host_main.c) */
	{ "performance.cpu_clock", _config_string, "\"1785\"", "HALO_CPU_CLOCK", _environment_value, _platform_android,
		"The CPU's clock. \"1785\" is 1.7 GHz, the most Nintendo's own games\n"
		"use. \"1020\" is 1 GHz, the console's handheld rate: it runs cooler and\n"
		"the battery lasts longer. \"stock\" leaves it as the console has it.\n"
		"Changes at once." },
#endif

	/* ---- debug: the Advanced part of the file, for testing and support */
	{ "debug.log_addresses", _config_boolean, "false", "HALO_LOG_ADDRESSES", _environment_set_is_true,
		_platform_all | _platform_server,
		"Write full internet addresses in debug.txt and the console. Don't\n"
		"post a debug.txt written with this on." },
	{ "debug.log_full_paths", _config_boolean, "false", "HALO_LOG_FULL_PATHS", _environment_set_is_true,
		_platform_all | _platform_server,
		"Write folder paths whole in debug.txt and the console, with this\n"
		"computer's account name. Off, your home folder is written as ~\n"
		"(%USERPROFILE% on Windows). Don't post a debug.txt written with this\n"
		"on. Takes effect at the next start." },
	{ "debug.presence_detail", _config_boolean, "false", "HALO_PRESENCE_DETAIL", _environment_set_is_true,
		_platform_all,
		"Tell your Delta friends a little more of what you're doing in Halo 2,\n"
		"for testing: the campaign's difficulty, or a playlist's lobby or game." },
	{ "debug.show_all_games", _config_boolean, "false", "HALO_SHOW_ALL_GAMES", _environment_set_is_true,
		_platform_all,
		"Online Games and the Server Browser list every game, those this build\n"
		"can't join too (marked by version), for tests. Off, they list only\n"
		"games you can join." },
	{ "debug.telnet_console", _config_boolean, "false", "HALO_TELNET_CONSOLE", _environment_set_is_true,
		_platform_all | _platform_server,
		"Open a console on 127.0.0.1, at debug.telnet_console_port. It has no\n"
		"password." },
	{ "debug.telnet_console_port", _config_integer, "2323", "HALO_TELNET_CONSOLE_PORT", _environment_value,
		_platform_all | _platform_server,
		"The telnet console's port." },
	{ "debug.independent_regional_bsp", _config_boolean, "false", "HALO_DEBUG_INDEPENDENT_REGIONAL_BSP",
		_environment_value, _platform_desktop | _platform_server,
		"Test independent MegaWorld regions. Enable on each peer in a private lobby.\n"
		"Regional matches started with this option close to mid-match joins." },
	{ "debug.lobby_preview", _config_string, "\"\"", "HALO_LOBBY_PREVIEW", _environment_value, _platform_desktop,
		"The game lobby over the main menu once, with sample players, for\n"
		"tests and screenshots: \"hosted\", \"joined\", \"server\",\n"
		"\"preview\" or \"local\" (split screen), then \":<players>\" (8), and\n"
		"\"long\" for long names,\n"
		"\"ffa\" for no teams, \"countdown\" for the countdown. Leave it\n"
		"empty for none." },
	{ "debug.network_test", _config_string, "\"\"", "HALO_NETWORK_TEST", _environment_value, _platform_all,
		"Automated system link tests: \"host:<map>\", \"local:<map>\" (split\n"
		"screen), \"join\", \"direct:127.x.x.x:port\" (PC loopback only),\n"
		"\"browse\" (the server browser's fullest game) or\n"
		"\"log\" (logs the game that runs); empty for none." },
	{ "debug.map_repositories", _config_string, "\"\"", "HALO_MAP_REPOSITORIES", _environment_value, _platform_all,
		"Tests: the community map repositories asked for a missing map, their\n"
		"addresses split by spaces. Leave it empty for HaloNet's." },
	{ "debug.network_test_start", _config_real, "15.0", "HALO_NETWORK_TEST_START", _environment_value, _platform_all,
		"Seconds after hosting before an automated test game starts." },
	{ "debug.network_test_kill", _config_real, "0.0", "HALO_NETWORK_TEST_KILL", _environment_value,
		_platform_all,
		"An automated test host kills its last player every this many seconds.\n"
		"0 never does." },
	{ "debug.network_test_team_change", _config_real, "0.0", "HALO_NETWORK_TEST_TEAM_CHANGE", _environment_value,
		_platform_all,
		"A test player changes teams every this many seconds. 0 never does." },
	{ "debug.network_test_pause", _config_real, "0.0", "HALO_NETWORK_TEST_PAUSE", _environment_value, _platform_all,
		"Seconds into a test game to open the pause menu. 0 never does." },
	{ "debug.network_test_moderate", _config_string, "\"\"", "HALO_NETWORK_TEST_MODERATE", _environment_value,
		_platform_all,
		"A test host's Moderation action on its first other player, like\n"
		"\"Kick\" or \"Ban forever\". Leave it empty for none." },
	{ "debug.network_test_moderate_time", _config_real, "20.0", "HALO_NETWORK_TEST_MODERATE_TIME", _environment_value,
		_platform_all,
		"Seconds into a test game before the host takes its Moderation action." },
	{ "debug.medal_test", _config_string, "\"\"", "HALO_MEDAL_TEST", _environment_value, _platform_all,
		"Tests: medals shown on the first player's HUD every 4 seconds, by\n"
		"their keys split by spaces (\"double_kill killing_spree\"), with\n"
		"display.medals on. Leave it empty for none." },
	{ "debug.network_test_profile", _config_boolean, "false", "HALO_NETWORK_TEST_PROFILE", _environment_value,
		_platform_desktop, "Test only. Load player one's last profile for local matches, offline hosts or loopback LAN guests with a disposable save root." },
	{ "debug.network_test_coop_heroic", _config_boolean, "false", "HALO_NETWORK_TEST_COOP_HEROIC", _environment_value,
		_platform_desktop, "Test only. Start an offline cooperative mission on Heroic before testing Continue." },
	{ "debug.network_test_coop_continue", _config_boolean, "false", "HALO_NETWORK_TEST_COOP_CONTINUE", _environment_value,
		_platform_desktop, "Test only. Select Continue for the isolated offline host's next campaign game." },
	{ "debug.network_test_local_players", _config_integer, "1", "HALO_NETWORK_TEST_LOCAL_PLAYERS", _environment_value,
		_platform_all,
		"A test machine's players, from 1 to 4." },
	{ "debug.network_test_lobby_map", _config_string, "\"\"", "HALO_NETWORK_TEST_LOBBY_MAP", _environment_value, _platform_all,
		"A test host changes its lobby to this map once another machine has joined." },
	{ "debug.network_test_score", _config_integer, "0", "HALO_NETWORK_TEST_SCORE", _environment_value, _platform_all,
		"The score a test game plays to. 0 uses the game type's own." },
	{ "debug.network_test_aim_ai_tick", _config_integer, "0", "HALO_NETWORK_TEST_AIM_AI_TICK", _environment_value,
		_platform_desktop, "First simulation tick for automated AI targeting after checkpoint recovery. Zero starts immediately." },
	{ "debug.network_test_aim_ai", _config_boolean, "false", "HALO_NETWORK_TEST_AIM_AI", _environment_set_is_true,
		_platform_desktop, "Aim and fire at visible hostile AI instead of players in automated multiplayer tests." },
	{ "debug.network_test_aim", _config_boolean, "false", "HALO_NETWORK_TEST_AIM", _environment_set_is_true,
		_platform_all,
		"Each automated test player aims at the next player (where\n"
		"debug.network_test_shoot's hits land) and holds the trigger: aimed hits,\n"
		"which the host's fair play checks (network.fair_play) must deal." },
	{ "debug.network_test_cheat", _config_string, "\"\"", "HALO_NETWORK_TEST_CHEAT", _environment_value, _platform_all,
		"The automated test player moves as a cheat's game would: \"teleport\" (6\n"
		"world units ahead every 5 seconds) or \"fly\" (3 up, hovering, 4 seconds\n"
		"of every 10), for the host's fair play checks to refuse and count; empty\n"
		"for none." },
	{ "debug.network_test_watch", _config_boolean, "false", "HALO_NETWORK_TEST_WATCH", _environment_set_is_true,
		_platform_all,
		"The automated test player signs in to a dedicated server's moderation\n"
		"and, once the server gives its key a role, watches the first other\n"
		"player (the Moderation screen's Watch)." },
	{ "debug.network_test_shoot", _config_real, "0.0", "HALO_NETWORK_TEST_SHOOT", _environment_value, _platform_all,
		"Each test player hits the next one every this many seconds. 0 never\n"
		"does." },
	{ "debug.network_test_shoot_walls", _config_boolean, "false", "HALO_NETWORK_TEST_SHOOT_WALLS", _environment_value,
		_platform_all,
		"The test players' hits also go through walls (the host refuses them)." },
	{ "debug.network_test_vehicle", _config_real, "0.0", "HALO_NETWORK_TEST_VEHICLE", _environment_value, _platform_all,
		"Seconds into a test game to seat the last player in a vehicle. 0 never\n"
		"does. Negative seconds stage a private two-player co-op hijack attempt on Windows." },
	{ "debug.network_test_boarding_tank", _config_integer, "0", "HALO_NETWORK_TEST_BOARDING_TANK", _environment_value, _platform_all,
		"Private co-op Scorpion test. 1 strikes then jumps, 2 strikes until takeover." },
	{ "debug.network_test_boarding_leave", _config_boolean, "false", "HALO_NETWORK_TEST_BOARDING_LEAVE", _environment_value, _platform_all,
		"Leave the private co-op boarding fixture during the guest vault." },
	{ "debug.network_test_pickup", _config_real, "0.0", "HALO_NETWORK_TEST_PICKUP", _environment_value, _platform_all,
		"Seconds into a test game to stand the last player on a weapon. 0 never\n"
		"does." },
	{ "debug.network_test_pickup_weapon", _config_string, "\"\"", "HALO_NETWORK_TEST_PICKUP_WEAPON", _environment_value,
		_platform_all,
		"The weapon for debug.network_test_pickup, by part of its tag name.\n"
		"Leave it empty for any." },
	{ "debug.network_test_cues", _config_string, "\"\"", "HALO_NETWORK_TEST_CUES", _environment_value, _platform_all,
		"Console lines an automated test runs at a game second, from the first tick\n"
		"every player of debug.network_test_cue_players has a unit:\n"
		"\"<second> <line>|<second> <line>...\" (the host's, or a game of one machine;\n"
		"not on the web)." },
	{ "debug.network_test_cue_players", _config_integer, "1", "HALO_NETWORK_TEST_CUE_PLAYERS", _environment_value,
		_platform_all,
		"The players debug.network_test_cues waits for." },
	{ "debug.network_test_public", _config_boolean, "false", "HALO_NETWORK_TEST_PUBLIC", _environment_value,
		_platform_all,
		"The network test's host lists its game in the server browser, as Create\n"
		"Game > Internet's PUBLIC does (debug.network_test \"browse\" joins it)." },
	{ "debug.network_test_pickup_every", _config_real, "0.0", "HALO_NETWORK_TEST_PICKUP_EVERY", _environment_value,
		_platform_all,
		"Repeats debug.network_test_pickup this many seconds after each one (for\n"
		"the map's items to be taken and come back). 0 picks up once." },
	{ "debug.network_test_scenery", _config_string, "\"\"", "HALO_NETWORK_TEST_SCENERY", _environment_value,
		_platform_all, "Exact scenery tag path to inspect at the network test item interval. Empty disables." },
	{ "debug.network_test_items", _config_real, "0.0", "HALO_NETWORK_TEST_ITEMS", _environment_value, _platform_all,
		"Every this many seconds of a test game, each machine logs every weapon,\n"
		"equipment and vehicle it has, where it is and who holds it (the host\n"
		"also the map's item spawns, once a game), for the machines' items to be\n"
		"compared (tools/item_sync_check.py). 0 never does." },
	{ "debug.network_test_actors", _config_real, "0.0", "HALO_NETWORK_TEST_ACTORS", _environment_value, _platform_all,
		"Every this many seconds of a test game, log actual AI-driven units and\n"
		"remembered corpses: network handles, positions, health, seats and deaths,\n"
		"with cinematic and BSP state. 0 never does. At most one snapshot per\n"
		"tick, bounded by the actor capacity; intervals above an hour use an hour." },
	{ "debug.network_test_shots", _config_boolean, "false", "HALO_NETWORK_TEST_SHOTS", _environment_value,
		_platform_all,
		"In a test game, each machine logs every round it fires, as the shots'\n"
		"spread drew it, and where its projectile ended, for the machines' shots\n"
		"to be compared (tools/shot_sync_check.py); a joining machine's player\n"
		"holds the trigger a second in every three." },
	{ "debug.network_shots_own_random", _config_boolean, "false", "HALO_NETWORK_SHOTS_OWN_RANDOM", _environment_value,
		_platform_all,
		"In a network game, each machine draws the rounds' error from its own\n"
		"random numbers, as builds before 0.9.4 did, instead of alike on every\n"
		"machine (for comparing the two)." },
	{ "debug.network_test_bomb", _config_real, "0.0", "HALO_NETWORK_TEST_BOMB", _environment_value, _platform_all,
		"For an automated test Bomb game (host:<map>:grifball). After this many\n"
		"seconds, and again each time that long after, the last player is stood\n"
		"on the bomb. Three seconds later they are put in the goal their team\n"
		"attacks. 0 never does." },
	{ "debug.network_test_bomb_in_goal", _config_boolean, "false", "HALO_NETWORK_TEST_BOMB_IN_GOAL",
		_environment_value, _platform_all,
		"With debug.network_test_bomb: the host first lays the bomb in the goal\n"
		"the last player's team attacks, then stands the player on it. That is\n"
		"like a bomb thrown down in the goal and picked up again." },
	{ "debug.network_test_bomb_throw", _config_boolean, "false", "HALO_NETWORK_TEST_BOMB_THROW",
		_environment_value, _platform_all,
		"With debug.network_test_bomb: the joining machine's player holds the\n"
		"trigger for the first four seconds of each try. They pick the bomb up\n"
		"with it held, throw it down and pick it up again." },
#if HALO_MCC
	{ "debug.network_test_mcc_request", _config_boolean, "false", "HALO_NETWORK_TEST_MCC_REQUEST",
		_environment_value, _platform_all,
		"With debug.network_test \"join\": once joined, the machine asks the host\n"
		"for its MCC map package as OpenCE's client does (message 103), to see\n"
		"the host decline it. A test's probe." },
#endif
	{ "debug.network_test_bomb_keep", _config_boolean, "false", "HALO_NETWORK_TEST_BOMB_KEEP", _environment_value,
		_platform_all,
		"With debug.network_test_bomb: the carrier is not moved into the goal\n"
		"and keeps the bomb. debug.network_test_melee's hits then strike a\n"
		"carrier." },
	{ "debug.network_test_bomb_save", _config_boolean, "false", "HALO_NETWORK_TEST_BOMB_SAVE", _environment_value,
		_platform_all,
		"With debug.network_test_bomb: as the planted bomb arms, the host stands\n"
		"a player of the goal's team on it, which saves it. See\n"
		"game.bomb_arm_time." },
	{ "debug.network_test_fall", _config_real, "0.0", "HALO_NETWORK_TEST_FALL", _environment_value, _platform_all,
		"In an automated test game, the last player is lifted 10 world units\n"
		"every this many seconds, for a fall that kills. 0 never does." },
	{ "debug.network_test_melee", _config_real, "0.0", "HALO_NETWORK_TEST_MELEE", _environment_value, _platform_all,
		"Every this many seconds, an automated test host brings its last player\n"
		"in front of its first, and one strikes the other with melee. The host's\n"
		"player and the joining machine's take turns. 0 never does." },
	{ "debug.network_test_chat", _config_real, "0.0", "HALO_NETWORK_TEST_CHAT", _environment_value, _platform_all,
		"This many seconds into an automated test game each machine's player\n"
		"says a chat line to everyone, then to the team and to the vehicle (the\n"
		"host seats the last two players in one first), then the host mutes and\n"
		"unmutes a player, refuses a link and turns the chat off, and the\n"
		"clients type on the on-screen keyboard (port/linux/NETCODE.md); 0 never." },
	{ "debug.network_test_name", _config_string, "\"\"", "HALO_NETWORK_TEST_NAME", _environment_value, _platform_all,
		"The name this machine's player takes in an automated test game (ASCII);\n"
		"empty keeps its profile's." },
	{ "debug.network_test_password", _config_string, "\"\"", "HALO_NETWORK_TEST_PASSWORD", _environment_value,
		_platform_all,
		"With debug.network_test: the host's game password, like Server Setup's\n"
		"PASSWORD. A joining machine types it when its invite asks for one.\n"
		"Leave it empty for none." },
	{ "debug.network_test_invite_file", _config_string, "\"\"", "HALO_NETWORK_TEST_INVITE_FILE", _environment_value,
		_platform_all,
		"With debug.network_test's host: a file the host writes its invite link\n"
		"to once it has one, for a joining machine's command line. Leave it\n"
		"empty for none." },
	{ "debug.map_fetch_folder", _config_string, "\"\"", "HALO_MAP_FETCH_FOLDER", _environment_value,
		_platform_all,
		"With debug.network_test's fetch: the folder the host's map is written\n"
		"to (<name>.map.part, then <name>.map)." },
	{ "debug.map_fetch_result", _config_string, "\"\"", "HALO_MAP_FETCH_RESULT", _environment_value,
		_platform_all,
		"With debug.network_test's fetch: the file its result is written to (a\n"
		"JSON object). Leave it empty for result.json in the fetch's folder." },
	{ "debug.map_fetch_name", _config_string, "\"\"", "HALO_MAP_FETCH_NAME", _environment_value,
		_platform_all,
		"With debug.network_test's fetch: the map it came for (its file's name\n"
		"without .map). On another map the fetch leaves without asking. Leave\n"
		"it empty for any." },
	{ "debug.map_fetch_held", _config_string, "\"\"", "HALO_MAP_FETCH_HELD", _environment_value,
		_platform_all,
		"With debug.network_test's fetch: the map versions already held (8 hex\n"
		"digits each, separated by commas). On one of them the fetch leaves\n"
		"without asking." },
	{ "debug.map_fetch_maximum", _config_integer, "512", "HALO_MAP_FETCH_MAXIMUM", _environment_value,
		_platform_all,
		"With debug.network_test's fetch: the largest map it takes, in MB (up\n"
		"to 768)." },
	{ "debug.network_latency", _config_real, "0.0", "HALO_NETWORK_LATENCY", _environment_value,
		_platform_all | _platform_server,
		"Milliseconds to delay everything received. 0 for none." },
	{ "debug.network_loss", _config_real, "0.0", "HALO_NETWORK_LOSS", _environment_value, _platform_all | _platform_server,
		"Percent of received datagrams to drop. 0 for none." },
	{ "debug.network_corrupt", _config_real, "0.0", "HALO_NETWORK_CORRUPT", _environment_value,
		_platform_all | _platform_server,
		"Percent of received datagrams to damage. 0 for none." },
	{ "debug.network_corrupt_stream", _config_real, "0.0", "HALO_NETWORK_CORRUPT_STREAM", _environment_value,
		_platform_all | _platform_server,
		"Percent of stream reads to damage. 0 for none." },
	{ "debug.network_corrupt_after", _config_real, "0.0", "HALO_NETWORK_CORRUPT_AFTER", _environment_value,
		_platform_all | _platform_server,
		"Seconds after the start before anything is damaged." },
	/* (port, this fork: no variable of its own; HALO_STRUCTURE_CULLING is
	display.structure_culling's, OpenCE's tests as bits) */
	{ "debug.structure_culling", _config_boolean, "true", NULL, _environment_value, _platform_all,
		"Skip the level's surfaces that are off screen or face away. Turn it off\n"
		"to draw them as the original game does, to check a missing wall." },
	{ "debug.touch_targets", _config_boolean, "false", "HALO_TOUCH_TARGETS", _environment_set_is_true, _platform_all,
		"Outline the menus' tap targets and log each tap." },
	{ "debug.launcher_test", _config_string, "\"\"", "HALO_LAUNCHER_TEST", _environment_value, _platform_desktop,
		"Scripted input for the setup screen, for tests: steps like\n"
		"\"down,a,shot:maps,quit\" (launcher.c). Leave it empty for none." },
	{ "debug.dump_url", _config_string, "\"\"", "HALO_DUMP_URL", _environment_value, _platform_desktop,
		"Where Send my logs sends them, for tests. Leave it empty for the log\n"
		"dump site." },
	{ "debug.riding_damage_speed", _config_real, "0.0", "HALO_RIDING_DAMAGE_SPEED", _environment_value, _platform_all,
		"Riding: the closing speed (world units a tick) above which a vehicle\n"
		"still hurts a player who just left it; 0 takes twice the player's own\n"
		"run and jump speed." },
	{ "debug.riding_teleport_step", _config_real, "4.0", "HALO_RIDING_TELEPORT_STEP", _environment_value, _platform_all,
		"Riding: a vehicle that moves further in one update is teleported; its\n"
		"riders are not carried along but put in the air from it, keeping\n"
		"their motion, as if they had jumped." },
	{ "debug.riding_moved_alone", _config_real, "0.25", "HALO_RIDING_MOVED_ALONE", _environment_value, _platform_all,
		"Riding: a rider this far from where it ended its last tick was moved\n"
		"by something else, and is put in the air from the vehicle, keeping\n"
		"its motion, as if it had jumped." },
	{ "debug.riding_transition_leash", _config_real, "0.25", "HALO_RIDING_TRANSITION_LEASH", _environment_value, _platform_all,
		"Riding: the host's position allowance in world units during takeoff\n"
		"and landing disagreement; never a velocity or accumulated movement\n"
		"allowance. Non-finite or negative values mean none." },
	{ "debug.riding_look_carry", _config_boolean, "true", "HALO_RIDING_LOOK_CARRY", _environment_value, _platform_all,
		"Riding: the vehicle's turn turns the rider's view; false keeps the\n"
		"view where the player put it (a test aid)." },
	{ "debug.riding_air_grip", _config_real, "0.045", "HALO_RIDING_AIR_GRIP", _environment_value, _platform_all,
		"Riding: how much, each tick, the motion of a player in the air over\n"
		"the vehicle they left may change to follow its turns and its speed\n"
		"back up to the speed they jumped with, or inside a vehicle that\n"
		"encloses them any speeding up (world units a tick); a slowing\n"
		"vehicle is followed at once, never ahead of it." },
	{ "debug.riding_enclosure_grace_ticks", _config_real, "4", "HALO_RIDING_ENCLOSURE_GRACE_TICKS", _environment_value,
		_platform_all,
		"Riding: how many player ticks in a row a rider standing in an enclosed\n"
		"vehicle may miss its cabin test (sliding about) before the cabin counts\n"
		"as open (0 to 30)." },
	{ "debug.test_input", _config_string, "\"\"", "HALO_TEST_INPUT", _environment_value, _platform_all,
		"Scripted input on controller 1: \"bot:<seed>\", \"look:<seed>\" or\n"
		"\"menu:<buttons>\" (menu buttons one a second: a, b, x, y, up, down,\n"
		"left, right, start, back or wait); empty for none." },
	{ "debug.virtual_gamepads", _config_integer, "0", "HALO_VIRTUAL_GAMEPADS", _environment_value, _platform_desktop,
		"Attach this many SDL virtual gamepads (0 to 4), which the game takes for\n"
		"gamepads plugged in, for testing split screen; debug.virtual_gamepad_script\n"
		"drives them." },
	{ "debug.virtual_gamepad_script", _config_string, "\"\"", "HALO_VIRTUAL_GAMEPAD_SCRIPT", _environment_value,
		_platform_desktop,
		"What debug.virtual_gamepads press: \"<seconds> <pad> <what>; ...\", the\n"
		"seconds from when the network lobby first opens, the pad 1 to 4 (0: the\n"
		"keyboard, a SPACE and start Enter), and a button (a, b, x, y, start, back,\n"
		"up, down, left, right, lb, rb, lt, rt: pressed for 150 ms),\n"
		"\"walk\" (the sticks move from then on) or \"still\"." },
	{ "debug.bot_trace", _config_integer, "0", "HALO_BOT_TRACE", _environment_value, _platform_all,
		"Log each bot's state (bots.count) every this many seconds: where it is\n"
		"and goes, its path, target and weapon; 0 never." },
	{ "debug.ragdolls", _config_integer, "0", "HALO_RAGDOLLS_DEBUG", _environment_value, _platform_desktop,
		"Log ragdoll activity and timing. 2 also logs each rig." },
	{ "debug.campaign_checkpoint", _config_boolean, "false", "HALO_CAMPAIGN_CHECKPOINT", _environment_value, _platform_all,
		"With debug.determinism, start from u:\\bench\\savegame.bin. Record from real devices." },
	{ "debug.determinism", _config_string, "\"\"", "HALO_DETERMINISM", _environment_value, _platform_all,
		"The input replay check (tools/test_determinism.py). \"record:<file>\"\n"
		"writes each tick's player actions to the file. \"replay:<file>\" plays\n"
		"them back in place of the controllers. Leave it empty for none." },
	{ "debug.determinism_hashes", _config_string, "\"\"", "HALO_DETERMINISM_HASHES", _environment_value,
		_platform_all,
		"With debug.determinism: a file that gets a line of hashes of the game's\n"
		"state after each tick. Leave it empty for none." },
	{ "debug.determinism_positions", _config_string, "\"\"", "HALO_DETERMINISM_POSITIONS", _environment_value,
		_platform_all,
		"With debug.determinism: a file that gets each player's unit position,\n"
		"velocity and vitality after each tick (tools/test_tricks.py). Leave it\n"
		"empty for none." },
	{ "debug.determinism_ticks", _config_integer, "0", "HALO_DETERMINISM_TICKS", _environment_value, _platform_all,
		"With debug.determinism: quit after this many game ticks. 0 never does." },
	{ "debug.determinism_seed", _config_integer, "1", "HALO_DETERMINISM_SEED", _environment_value, _platform_all,
		"With debug.determinism: the game's random seed. A replay uses its\n"
		"recording's." },
	{ "debug.test_gamepads", _config_integer, "0", "HALO_TEST_GAMEPADS", _environment_value, _platform_desktop,
		"Virtual gamepads for split screen tests, up to 4. 0 for none.\n"
		"debug.test_input's \"menu:\" script presses their buttons and sticks as\n"
		"pad<n>:<button>. pad<n>:unplug and pad<n>:plug take one out and put\n"
		"it back." },
	{ "debug.prompt_device", _config_string, "\"\"", "HALO_PROMPT_DEVICE", _environment_value, _platform_all,
		"Draw the button prompts for one device, whatever is used, for\n"
		"screenshots and tests: \"keyboard\", \"xbox\", \"playstation\",\n"
		"\"nintendo\", \"steam_deck\", \"wiiu\" or \"steam_controller\". Leave it\n"
		"empty for the device used last." },
#ifndef HALO_CONSOLE_NO_UPDATER
	{ "debug.update_answer", _config_string, "\"\"", "HALO_UPDATE_ANSWER", _environment_value, _platform_desktop,
		"The answer to the update question, for tests: \"yes\", \"no\" or\n"
		"\"never\". Leave it empty to ask." },
#endif
#ifdef HALO_GUIDE
	{ "debug.delta_open", _config_boolean, "false", "HALO_DELTA_OPEN", _environment_set_is_true, _platform_all,
		"Open the Delta Guide once the menus or a map are up, for tests." },
	{ "debug.delta_toast", _config_string, "\"\"", "HALO_DELTA_TOAST", _environment_value, _platform_all,
		"Show a test notification with this text once. Leave it empty for none." },
	{ "debug.delta_section", _config_string, "\"\"", "HALO_DELTA_SECTION", _environment_value, _platform_all,
		"With debug.delta_open, the section it opens on (\"party\", \"friends\"),\n"
		"for tests. Leave it empty for the first." },
	{ "debug.delta_row", _config_integer, "-1", "HALO_DELTA_ROW", _environment_value, _platform_all,
		"With debug.delta_open, the row chosen once that section has it, for\n"
		"tests. -1 for none." },
	{ "debug.party_test", _config_string, "\"\"", "HALO_PARTY_TEST", _environment_value, _platform_all,
		"Party steps once the menus are up, one after another, separated by\n"
		"commas, for tests: \"create\", \"join:<code>\", \"invite:<handle>\"\n"
		"(FRIENDS' INVITE TO PARTY), or another action. Leave it empty for none." },
	{ "debug.delta_test", _config_string, "\"\"", "HALO_DELTA_TEST", _environment_value, _platform_all,
		"Buttons pressed in the Delta Guide once debug.delta_open opened it, one\n"
		"at a time, separated by ; (up, down, left, right, a, b, x, y, lb, rb,\n"
		"start, back, lt, rt), for tests.\n"
		"Debug builds only: a release build ignores it." },
	{ "debug.delta_sample", _config_boolean, "false", "HALO_DELTA_SAMPLE", _environment_set_is_true, _platform_all,
		"The Delta Guide signed in with made-up friends and a party, nothing\n"
		"asked of the site, for screenshots. Debug builds only: a release build\n"
		"ignores it." },
#endif
#ifdef HALO_CAPTURE
	{ "debug.clips_software", _config_boolean, "false", "HALO_CLIPS_SOFTWARE", _environment_set_is_true,
		_platform_desktop,
		"Encode clips in software even where there is a hardware encoder, for\n"
		"tests." },
#endif
	{ "debug.chat_test", _config_string, "\"\"", "HALO_CHAT_TEST", _environment_value, _platform_all,
		"Scripted chat for tests, as steps separated by ;. Each step is\n"
		"\"<seconds>:<all|team|server|mute|unmute|localmute|log|close|type>[:<text>]\".\n"
		"Leave it empty for none." },
	{ "debug.fixed_step", _config_boolean, "false", "HALO_FIXED_STEP", _environment_set_is_true, _platform_all,
		"A game of this machine alone runs one tick a frame, whatever time has\n"
		"passed, so that it plays the same every time (tests); game_speed has no\n"
		"effect." },
#ifdef HALO_PORT_VOICE_AUDIO
	{ "debug.voice_test", _config_string, "\"\"", "HALO_VOICE_TEST", _environment_value, _platform_all,
		"Voice chat tests: \"tone\" (a 440 Hz tone) or a WAV file (16-bit, 48 kHz)\n"
		"said in place of the microphone, all the time, or \"listen\" (nothing\n"
		"said), and each voice heard logged once a second. Leave it empty for\n"
		"none. Release builds ignore it." },
#endif
#ifndef HALO_CONSOLE_NO_AUDIO_PROBE
	{ "debug.audio_probe", _config_string, "\"\"", "HALO_AUDIO_PROBE", _environment_value, _platform_all | _platform_xbox,
		"A probe file to run (port/linux/game/audio_probe.c), named the way\n"
		"Halo names its files. d:\\ is the game's folder, which on the desktop\n"
		"is the data folder. Fractum Halo loads the probe's map, plays its sounds\n"
		"at its spots, records what it plays next to the file, and quits. Compare\n"
		"the recordings with tools/audio_probe_compare.py. Leave it empty for\n"
		"none." },
	{ "debug.audio_capture_seconds", _config_real, "0.0", "HALO_AUDIO_CAPTURE_SECONDS", _environment_value,
		_platform_all | _platform_xbox,
		"Record this many seconds of the sound of each game played: solo,\n"
		"system link or online. A log of the player's position and every sound\n"
		"started goes with it, to d:\\audio_probe\\capture-<map>-<n>-*. That\n"
		"folder must exist (port/linux/game/audio_probe.c). 0 for none." },
#endif
	{ "debug.exit_after", _config_real, "0.0", "HALO_EXIT_AFTER", _environment_value, _platform_all,
		"Quit this many seconds after the window opens (without a window, after\n"
		"the first frame); 0 never." },
	{ "debug.hidden_window", _config_boolean, "false", "HALO_HIDDEN_WINDOW", _environment_set_is_true, _platform_desktop,
		"Keep the window hidden, and never fullscreen." },
#ifndef HALO_PORT_VOICE
	/* (OpenCE's voice chat's, network_voice.c: the browser build's alone, which
	has no Delta Peer; the desktop's and Android's voice chat is
	ChupathingyCE's, voice_game.c, whose settings these names are there) */
	{ "debug.voice_test", _config_boolean, "false", "HALO_VOICE_TEST", _environment_set_is_true, _platform_all,
		"Voice chat's automated tests: a tone instead of the microphone, and\n"
		"each voice heard logged once a second." },
#endif
#ifdef HALO_VULKAN
	{ "debug.vk_present_marker", _config_boolean, "false", "HALO_VK_PRESENT_MARKER", _environment_set_is_true, _platform_android,
		"Under the Vulkan renderer, draw a red square at the top left and a green one\n"
		"at the top right of the picture, so that a screenshot shows which way up it is." },
	{ "debug.vk_self_test", _config_boolean, "false", "HALO_VK_SELF_TEST", _environment_set_is_true, _platform_android,
		"Under the Vulkan renderer, try the renderer's clears and the copying of a\n"
		"draw's data on small targets of its own at start-up; the log says ok or FAILED." },
	{ "debug.vk_validation", _config_boolean, "false", "HALO_VK_VALIDATION", _environment_set_is_true, _platform_android,
		"Turn on Vulkan's validation layer in the Vulkan renderer, when the app\n"
		"carries it (configure.py --android-vulkan-validation)." },
#endif
	{ "debug.null_renderer", _config_boolean, "false", "HALO_NULL_RENDERER", _environment_set_is_true, _platform_all,
		"Run without a window, and draw nothing." },
	{ "debug.gl_debug", _config_boolean, "false", "HALO_GL_DEBUG", _environment_set_is_true, _platform_all,
		"Report OpenGL errors in the log." },
#if HALO_MCC
	{ "debug.workshop_offer", _config_string, "\"\"", "HALO_WORKSHOP_OFFER", _environment_value, _platform_desktop,
		"A join's missing Workshop map offered over the main menu once, as\n"
		"\"<item id>:<title>\", for tests. Leave it empty for none." },
	{ "debug.workshop_search", _config_string, "\"\"", "HALO_WORKSHOP_SEARCH", _environment_value, _platform_desktop,
		"The Delta Guide Workshop's search box shown with these words, then\n"
		"searched, for screenshots. Leave it empty for none." },
	{ "debug.workshop_setup", _config_string, "\"\"", "HALO_WORKSHOP_SETUP", _environment_value, _platform_desktop,
		"The Delta Guide Workshop's setup rows shown as given, for screenshots:\n"
		"\"steam=1,signin=0\" (0 Ready, 1 To do, 2 Working, 3 Not available);\n"
		"\"client\" shows the Steam client's rows." },
	{ "debug.workshop_play", _config_string, "\"\"", "HALO_WORKSHOP_PLAY", _environment_value, _platform_desktop,
		"The Delta Guide Workshop's PLAY pressed once on this installed item,\n"
		"\"<item id>\" or \"<item id>:<seconds>\" after the main menu or a game\n"
		"is up (4 by default); \":lobby\" after it: in a lobby this machine\n"
		"hosts, \":game\": in a game. For tests. Debug builds only. Leave it empty for none." },
	{ "debug.workshop_steamcmd", _config_boolean, "false", "HALO_WORKSHOP_STEAMCMD", _environment_set_is_true,
		_platform_desktop,
		"Workshop downloads with steamcmd (paths.steamcmd) instead of the game's own\n"
		"Steam download, as before it had one. A fallback for tests." },
	{ "debug.steam_link_file", _config_boolean, "false", "HALO_STEAM_LINK_FILE", _environment_set_is_true,
		_platform_desktop,
		"Keep the Steam link's token in its file in the data folder, never the\n"
		"system's secret store (the Keychain), for tests." },
	{ "debug.steam_link_fake", _config_string, "\"\"", "HALO_STEAM_LINK_FAKE", _environment_value, _platform_desktop,
		"Steam's link and the Workshop's downloads played out without Steam, for\n"
		"screenshots: \"linked\", \"link=offline\", \"link=expire\", \"get=ok\",\n"
		"\"get=offline\", \"get=notowned\", \"get=diskfull\", \"get=busy\", \"get=retry\",\n"
		"joined by commas.\n"
		"Leave it empty for none." },
	{ "debug.workshop_no_steam", _config_boolean, "false", "HALO_WORKSHOP_NO_STEAM", _environment_set_is_true,
		_platform_desktop,
		"The Delta Guide's Workshop marks an item subscribed without opening\n"
		"Steam, for tests." },
#endif
	{ "debug.menu_open", _config_string, "\"\"", "HALO_MENU_OPEN", _environment_value, _platform_all,
		"Start on this menu screen instead of the main menu. Leave it empty for\n"
		"the main menu." },
	{ "debug.gpu_flush_draws", _config_integer, "-1", "HALO_GPU_FLUSH_DRAWS", _environment_value, _platform_desktop,
		"Flush the GPU every this many draws. -1 means every 3 on Intel with\n"
		"Mesa. 0 never does." },
	{ "debug.gpu_visibility_readback", _config_string, "\"auto\"", "HALO_GPU_VISIBILITY_READBACK", _environment_value, _platform_desktop,
		"How lens flare and light glow tests get their results. auto reads\n"
		"them on the CPU except on NVIDIA. cpu or buffer forces one." },
	{ "debug.door_portals_log", _config_boolean, "false", "HALO_DOOR_PORTALS_LOG", _environment_set_is_true, _platform_all,
		"Log which level portals each door covers, as it is paired with them." },
#ifdef HALO_SHADER_PREP
	{ "debug.draw_every_shader", _config_boolean, "false", "HALO_DRAW_EVERY_SHADER", _environment_set_is_true,
		_platform_all,
		"Draw a map's first frame first, unseen, through every shader its tags\n"
		"hold, so that its shader key list has them all: how the stock maps' list\n"
		"is made (tools/shader_keys.py)." },
	{ "debug.frame_hitches", _config_integer, "0", "HALO_FRAME_HITCHES", _environment_value, _platform_all,
		"Log every frame in a map's first minute that comes more than this many\n"
		"milliseconds after the one before it, and how many there were. 33 is\n"
		"two frames at 60 Hz. 0 for none." },
	{ "debug.frame_log", _config_string, "\"\"", "HALO_FRAME_LOG", _environment_value, _platform_all,
		"A file to write a line to for each frame drawn once a determinism\n"
		"replay's game has started (the benchmark, tools/bench.py): the game's\n"
		"tick, the frame's microseconds since the one before, and the game\n"
		"thread's CPU microseconds in it (-1 where not known). Leave it empty\n"
		"for none." },
	{ "debug.frame_times", _config_string, "\"\"", "HALO_FRAME_TIMES", _environment_value, _platform_all,
		"A file to write every frame's time to: the wall clock, the milliseconds\n"
		"since the frame before, the map; and a line when a map has loaded. For\n"
		"the renderer measurements: with it, bgfx does not pace a covered window\n"
		"to the display either. It stops after 250000 lines (about 10 MB).\n"
		"Leave it empty for none." },
#endif
	{ "debug.gpu_stats", _config_boolean, "false", "HALO_GPU_STATS", _environment_set_is_true, _platform_all,
		"Log the renderer's draw counts once a second." },
	{ "debug.gpu_draw_list", _config_boolean, "false", "HALO_GPU_DRAW_LIST", _environment_set_is_true, _platform_all,
		"The console's draw_list command: the next frame's draws, one line each\n"
		"with its shaders, textures, states, primitives and whether it was\n"
		"drawn, to logs/draw-list-<name>.txt. OpenGL and bgfx write the same\n"
		"form: tools/draw_hash.py lists compares two." },
	{ "debug.gpu_trace_frame", _config_integer, "-1", "HALO_GPU_TRACE", _environment_value, _platform_all,
		"Log every draw of this frame. -1 for none." },
	{ "debug.gpu_trace_constants", _config_boolean, "false", "HALO_GPU_TRACE_CONSTANTS", _environment_set_is_true, _platform_all,
		"With debug.gpu_trace_frame, also log the vertex shader constants." },
	{ "debug.gpu_skip_vertex_shaders", _config_string, "\"\"", "HALO_GPU_SKIP_VS", _environment_value, _platform_all,
		"Ids of vertex shaders not to draw with, separated by commas." },
	{ "debug.gpu_dump_shaders", _config_string, "\"\"", "HALO_GPU_DUMP_SHADERS", _environment_value, _platform_all,
		"A folder to write the generated GLSL to. Leave it empty for none." },
	{ "debug.gpu_debug_expression", _config_string, "\"\"", "HALO_GPU_DEBUG_EXPR", _environment_value, _platform_all,
		"A GLSL expression every pixel shader shows instead of its result." },
	{ "debug.gpu_debug_texture0", _config_boolean, "false", "HALO_GPU_DEBUG_T0", _environment_set_is_true, _platform_all,
		"Pixel shaders show their first texture." },
	{ "debug.gpu_debug_flat", _config_boolean, "false", "HALO_GPU_DEBUG_FLAT", _environment_set_is_true, _platform_all,
		"Pixel shaders show their vertex color." },
	{ "debug.pathtrace_scene", _config_string, "\"\"", "HALO_PATHTRACE_SCENE", _environment_value, _platform_windows,
		"Capture one loaded gameplay BSP and camera to a new OBJ relative to the data folder (Windows64)." },
	{ "debug.pathtrace_provider", _config_string, "\"\"", "HALO_PATHTRACE_PROVIDER", _environment_value, _platform_windows,
		"Opt in to the private OpenRemix preview with a trusted local Win64 provider DLL. Requires the OpenRemix SDK build and Vulkan." },
	{ "debug.pathtrace_fsr", _config_string, "\"off\"", "HALO_PATHTRACE_FSR", _environment_value, _platform_windows,
		"Private OpenRemix FSR 3.1 upscaling. Choose off, quality, balanced or performance. HUD and weapons render at output resolution." },
	{ "debug.pathtrace_temporal", _config_boolean, "true", "HALO_PATHTRACE_TEMPORAL", _environment_value, _platform_windows,
		"Private OpenRemix temporal filtering at native resolution. FSR uses its own temporal resolve." },
	{ "debug.pathtrace_samples", _config_integer, "0", "HALO_PATHTRACE_SAMPLES", _environment_value, _platform_windows,
		"OpenRemix samples per pixel. Zero uses the tracing mode budget. Set 1 to 16 to override." },
	{ "debug.pathtrace_material_textures", _config_boolean, "false", "HALO_PATHTRACE_TEXTURES", _environment_set_is_true, _platform_windows,
		"Save native base textures and baked lightmaps next to a private BSP capture (Windows64). Up to 32 MiB." },
	{ "debug.screenshot_directory", _config_string, "\"\"", "HALO_SCREENSHOT_DIR", _environment_value, _platform_all,
		"A folder to save frames to, with debug.screenshot_every. Leave it empty\n"
		"for none." },
	{ "debug.screenshot_every", _config_integer, "0", "HALO_SCREENSHOT_EVERY", _environment_value, _platform_all,
		"Save every this many frames to debug.screenshot_directory. 0 for none." },
	{ "debug.screenshot_limit", _config_integer, "0", "HALO_SCREENSHOT_LIMIT", _environment_value, _platform_all,
		"Maximum periodic screenshot requests per run. 0 for unlimited. Manual screenshots are separate." },
	{ "debug.screenshot_window", _config_boolean, "false", "HALO_SCREENSHOT_WINDOW", _environment_set_is_true,
		_platform_all,
		"With debug.screenshot_every, save the window as shown instead of the\n"
		"game's frame." },
	{ "debug.texture_dump_directory", _config_string, "\"\"", "HALO_TEXTURE_DUMP", _environment_value, _platform_all,
		"A folder to write every texture to as it is uploaded. Leave it empty\n"
		"for none." },
#ifndef HALO_CONSOLE_NO_DISCORD
	{ "debug.discord_log", _config_boolean, "false", "HALO_DISCORD_LOG", _environment_set_is_true,
		_platform_desktop,
		"Log each activity sent to Discord." },
#endif
	{ "debug.texture_log", _config_boolean, "false", "HALO_TEXTURE_LOG", _environment_set_is_true, _platform_all,
		"Log texture uploads." },
	{ "debug.texture_no_cache", _config_boolean, "false", "HALO_TEXTURE_NO_CACHE", _environment_set_is_true, _platform_all,
		"Upload textures again every time they are used." },
	{ "debug.sample_seconds", _config_real, "0.0", "HALO_SAMPLE", _environment_value, _platform_android,
		"Log where every game thread is this often, in seconds. 0 never does." },
	{ "debug.memory_watch", _config_boolean, "true", NULL, _environment_value, _platform_android,
		"Notice the game's writes to cached textures and vertices by page\n"
		"protection; false compares page contents once a frame instead, which is\n"
		"slower. Under ARM translation (the x86 emulator) the app always compares\n"
		"contents. Read by the app from the file (port/android/host/host_main.c)." },
#ifdef HALO_PROFILE
	{ "debug.profile_record", _config_boolean, "false", "HALO_PROFILE_RECORD", _environment_value, _platform_all,
		"Record a profile with no command (configure.py --profile builds): from\n"
		"when profile_record_when says until profile_stop, a map change or the\n"
		"end, into numbered part files in the data folder's profiles folder\n"
		"(tools/net_report.py reads it)." },
	{ "debug.profile_record_when", _config_string, "\"start\"", "HALO_PROFILE_RECORD_WHEN", _environment_value,
		_platform_all,
		"\"start\": from the first frame until the first map change; \"game\":\n"
		"each game that is not the main menu, a recording each, until its map\n"
		"goes." },
	{ "debug.profile_memory", _config_integer, "256", "HALO_PROFILE_MEMORY", _environment_value, _platform_all,
		"Megabytes a recording keeps in memory, 4 to 1024: two halves, each\n"
		"written out as a part when it fills." },
#endif
#ifdef HALO_SWITCH_CONSOLE
	/* read by the Switch host (port/switch/host/host_main.c, host_dk.c) */
#endif
#ifdef HALO_SWITCH_CONSOLE
	/* the Switch's: read by the deko3d renderer in the guest
	(port/switch/guest/d3d8_dk.c, nv2a_psh_dk.c) and by the host from
	config.toml itself (port/switch/host/host_main.c, host_dk.c) */
	{ "debug.log_files", _config_boolean, "true", "HALO_LOG_FILES", _environment_value, _platform_android,
		"Write the logs to files: debug.txt next to the data, and halo.log.\n"
		"false writes neither, which saves the card a write for each line. Then\n"
		"nothing is kept to say what went wrong. halo.log follows the change at\n"
		"the next start." },
	{ "debug.resolution_uncapped", _config_boolean, "false", "HALO_RESOLUTION_UNCAPPED", _environment_value,
		_platform_android,
		"Draw at display.resolution_limit's lines even past what the console\n"
		"shows, scaled down to fit. A Switch Lite (720p) can draw 1080p this way,\n"
		"to test a docked console's GPU load. Changes at once." },
	{ "debug.mic_probe", _config_boolean, "false", "HALO_MIC_PROBE", _environment_set_is_true, _platform_android,
		"For two minutes from the start, log what the console's microphone\n"
		"hears: its inputs, the format it gives and the sound's level each\n"
		"second (port/switch/host/host_mic_probe.c). Takes effect at the next\n"
		"start." },
	{ "debug.gpu_trace", _config_boolean, "false", "HALO_GPU_TRACE_FAULTS", _environment_set_is_true, _platform_android,
		"Keep a record of the GPU's last commands. After a GPU fault, write it\n"
		"and the console's account of the fault to halo.log\n"
		"(port/switch/host/host_dk.c). It costs the GPU some time. Takes effect\n"
		"at the next start." },
	{ "debug.gpu_fault_test", _config_boolean, "false", "HALO_GPU_FAULT_TEST", _environment_set_is_true,
		_platform_android,
		"Make the GPU fault on purpose at the 1200th frame, to see\n"
		"debug.gpu_trace's record. Takes effect at the next start." },
	{ "debug.gpu_profile", _config_boolean, "false", "HALO_GPU_PROFILE", _environment_set_is_true, _platform_android,
		"Every 300 frames, log the GPU's time for each part of the frame, like\n"
		"the sky, the objects and the fog, and what a frame asks of it. Takes\n"
		"effect at the next start." },
	{ "debug.gpu_capture", _config_boolean, "false", "HALO_GPU_CAPTURE", _environment_set_is_true, _platform_android,
		"With debug.gpu_profile: time one frame in every 300, draw by draw, and\n"
		"log the GPU's time by shader, target and kind of command. Takes effect\n"
		"at the next start." },
	{ "debug.gpu_experiment", _config_string, "\"\"", "HALO_GPU_EXPERIMENT", _environment_value, _platform_android,
		"Measure what a change could save, as a list separated by commas.\n"
		"\"no_compression\" draws render targets without hardware compression.\n"
		"\"no_target_barriers\" skips the wait before a render target change,\n"
		"and may draw wrong. \"lod_bias\" samples textures three levels smaller,\n"
		"so they blur. Leave it empty for none. Takes effect at the next start." },
	{ "debug.gpu_shader_ranges", _config_boolean, "true", "HALO_GPU_SHADER_RANGES", _environment_value,
		_platform_android,
		"Leave out the pixel shader clamps their values can't need\n"
		"(port/switch/guest/nv2a_psh_dk.c). false writes them all, as before,\n"
		"to compare. Takes effect at the next start." },
	{ "debug.gpu_texture_clip", _config_string, "\"on\"", "HALO_GPU_TEXTURE_CLIP", _environment_value,
		_platform_android,
		"Draw shadows cast on the level only over their map: \"on\" or \"off\".\n"
		"\"wide\" clips them at limits nothing reaches, to measure the clip's\n"
		"own effect. Takes effect at the next start." },
	{ "debug.original_zoom", _config_boolean, "false", "HALO_ORIGINAL_ZOOM", _environment_value, _platform_android,
		"Draw the zoom's blur the way the game does, in passes over the whole\n"
		"screen. false draws it on a small copy and blends that over once, which\n"
		"takes about 3.7 ms less of the GPU's frame at 720p. Takes effect at\n"
		"the next start." },
	{ "debug.gpu_blend_discard", _config_boolean, "true", "HALO_GPU_BLEND_DISCARD", _environment_value,
		_platform_android,
		"Skip a blended draw's pixels that would leave the screen as it was,\n"
		"like the empty parts of particles and glows. false blends them all,\n"
		"as before, to compare. Takes effect at the next start." },
	{ "debug.render_thread", _config_boolean, "true", "HALO_RENDER_THREAD", _environment_value, _platform_android,
		"Turn the game's drawing commands into the GPU's on a thread of their\n"
		"own, on another core, while the game goes on with its next frame.\n"
		"false runs them on the game's thread, as before. Takes effect at the\n"
		"next start." },
	{ "debug.gpu_draw_scissor", _config_boolean, "true", "HALO_GPU_DRAW_SCISSOR", _environment_value,
		_platform_android,
		"Draw an object's shadow and a dynamic light's pass only inside the\n"
		"part of the screen they can change. false draws their whole\n"
		"triangles, as before, to compare. Takes effect at the next start." },
	{ "debug.original_blur", _config_boolean, "false", "HALO_ORIGINAL_BLUR", _environment_value, _platform_android,
		"Draw a blur screen effect, as in cutscenes, the way the game does: in\n"
		"passes over the whole screen. false draws its passes on a small copy.\n"
		"Takes effect at the next start." },
	{ "debug.gpu_glsl_folder", _config_string, "\"\"", "HALO_GPU_GLSL_FOLDER", _environment_value, _platform_android,
		"A folder to write each shader the game draws with to, as GLSL named by\n"
		"its hash. Those are the names debug.gpu_capture logs. The folder must\n"
		"exist. Leave it empty for none." },
	{ "debug.profiler", _config_boolean, "false", "HALO_PROFILER", _environment_set_is_true, _platform_android,
		"Profile Fractum Halo. It samples where its threads are debug.profile_hz\n"
		"times a second, and writes the counts to the profile folder every 20\n"
		"seconds, for tools/switch_profile.py. Takes effect at the next start." },
	{ "debug.profile_hz", _config_integer, "500", "HALO_PROFILE_HZ", _environment_value, _platform_android,
		"The profiler's samples a second, when debug.profiler is on." },
	{ "debug.texture_verify_compressed", _config_boolean, "false", "HALO_TEXTURE_VERIFY_COMPRESSED",
		_environment_set_is_true, _platform_android,
		"Read each DXT-compressed texture back after it is written, and log\n"
		"where it differs from the game's bytes (port/switch/host/host_dk.c).\n"
		"It is slow: it waits for the GPU each time. Takes effect at the next\n"
		"start." },
#endif

	/* ---- console: the original Xbox's own (port/xbox/src/xbox_config.c),
	once empty files beside default.xbe (D:\memory_64.txt and the rest), and
	the consoles' on the shared GL layer */
	{ "console.bypass_security", _config_boolean, "false", NULL, _environment_value, _platform_xbox,
		"Start the network in its open mode, XNet without its security.\n"
		"Internet play, the game list and play with the PC builds need it.\n"
		"false keeps System Link's security, with Xboxes only.\n"
		"tools/xbox_package.py writes true unless you pass --secure. Read when\n"
		"Fractum Halo starts." },
	{ "console.xnet_pages", _config_integer, "40", NULL, _environment_value, _platform_xbox,
		"The network's own memory with console.bypass_security on, in 4 KB\n"
		"pages, 24 to 128. 40 is the default. The retail game's System Link\n"
		"used 24 and a dashboard uses 64. More can help a busy internet game\n"
		"and costs a 64 MB console the memory. Read when the network starts." },
	{ "console.memory_class", _config_string, "\"auto\"", NULL, _environment_value, _platform_xbox,
		"The console's memory class. \"auto\" uses the console's own. A console\n"
		"with 128 MB or more, like the common upgrade or a devkit, gets extras:\n"
		"larger texture and sound caches, render buffers and network queues.\n"
		"\"64\" uses a stock Xbox's sizes on any console, to test the 64 MB\n"
		"baseline or when an extra misbehaves. The game itself stays the same." },
	{ "console.delta", _config_string, "\"auto\"", NULL, _environment_value, _platform_xbox,
		"Delta Peer. When you join a game whose host offers it, tell the host\n"
		"this is an Xbox: its platform and memory, nothing else. The stats site,\n"
		"the scoreboard and the server then show Xbox. \"auto\" is on. \"off\"\n"
		"uses the legacy protocol alone. The game plays the same either way." },
	{ "console.game_list_server", _config_string, "\"\"", NULL, _environment_value, _platform_xbox,
		"Where to get the game list when warthog.milenko.org does not resolve:\n"
		"\"host\" or \"a.b.c.d\", with \":port\" if needed. Leave it empty for\n"
		"none." },
	{ "console.join", _config_string, "\"\"", NULL, _environment_value, _platform_xbox,
		"For testing joins without the game list. System Link joins a host's\n"
		"LAN address, like \"192.168.1.20\", directly. Y in ONLINE GAMES joins\n"
		"an invite, like \"halo://join/...\". Leave it empty for none." },
	{ "console.trace", _config_boolean, "false", NULL, _environment_value, _platform_xbox,
		"Detailed traces in debug.txt, for reporting a join that fails: the\n"
		"main loop each second, every hop of an internet join and the games\n"
		"advertised. Other hosts show only as tags, never by their addresses." },
	{ "console.log_flush", _config_string, "\"buffered\"", NULL, _environment_value, _platform_xbox,
		"When debug.txt is written. \"buffered\" keeps lines in memory and\n"
		"writes them together: once a second, when 8 KB are waiting, and at\n"
		"once for an assert, an exit or a crash. \"every_line\" writes each line\n"
		"as it comes. That is slow, with a file opened for each, but it keeps\n"
		"even the last line before the console stops, for a crash hunt." },
	{ "console.perf_log", _config_boolean, "false", NULL, _environment_value, _platform_xbox | _platform_console_gl,
		"For finding what makes a scene slow. Once a second, write a line to\n"
		"debug.txt with the frame time, average and worst, and the time each\n"
		"part of the frame took: game ticks, the render's parts, sound, network,\n"
		"present and the wait for the screen. The line also has the draw calls\n"
		"and objects drawn. Zooming in or out adds a line. Read when\n"
		"Fractum Halo starts." },
	{ "console.perf_gpu_sync", _config_boolean, "false", NULL, _environment_value, _platform_xbox,
		"With console.perf_log: wait for the graphics chip to finish at each\n"
		"timed part of the render. Each part's time is then what the chip spent\n"
		"drawing it, not only the processor's share. It slows the game down.\n"
		"Read when Fractum Halo starts." },
	{ "console.frame_overlap", _config_boolean, "false", NULL, _environment_value, _platform_console_gl,
		"A test for the frame rate: start the next frame while the graphics\n"
		"chip still draws this one and the screen waits to show it, as most\n"
		"Wii U games do. A scene whose processor and chip work, one after the\n"
		"other, take more than a sixtieth of a second can then still hold 60\n"
		"frames a second, with the picture shown one frame later. false, the\n"
		"default, waits for each frame to be on the screen before the next\n"
		"starts. Read when it changes." },
	{ "console.visibility_test_runs", _config_boolean, "true", NULL, _environment_value, _platform_console_gl,
		"Draw the lens flares' visibility tests as one run. After the first,\n"
		"each test keeps the first one's state and is only a query and a draw\n"
		"call. The picture is the same. false draws each test in full, to\n"
		"compare. Read when Fractum Halo starts." },
	{ "console.native_tiled_textures", _config_boolean, "false", NULL, _environment_value, _platform_console_gl,
		"With display.renderer = \"native\": textures in the GPU's tiled layout,\n"
		"which it samples faster. A test: false keeps them linear, as the\n"
		"other renderer makes them. Read when Fractum Halo starts." },
	{ "console.native_in_place", _config_boolean, "true", NULL, _environment_value, _platform_console_gl,
		"With display.renderer = \"native\": the graphics chip reads the map's\n"
		"vertices where they are in memory. false copies every vertex for each\n"
		"frame instead, as the other renderer does: slower, for comparing when\n"
		"models look broken. Read when Fractum Halo starts." },
	{ "console.picture_frame", _config_integer, "0", NULL, _environment_value, _platform_console_gl,
		"For comparing the renderers: the picture of this frame, and of the\n"
		"frame three times as late, written beside the game as pictureN.raw\n"
		"(the console's own pixels, untiled). 0, the default, writes none." },
	{ "console.widget_pool_log", _config_boolean, "false", NULL, _environment_value,
		_platform_xbox | _platform_console_gl,
		"For sizing the menus' memory: write a line to debug.txt each time the\n"
		"menus reach a new high in widget memory, by 1 KB or more, with the\n"
		"pool's size. Read once the menus start." },
	{ "console.debug_geometry", _config_boolean, "false", NULL, _environment_value, _platform_xbox,
		"For development: the debug build's debug geometry, the lines and\n"
		"triangles that debug commands draw. Its buffers take 1440 KB. It is\n"
		"off because the retail game had none, and a stock 64 MB console may\n"
		"not have the room." },
	{ "console.simulate_64mb", _config_boolean, "false", NULL, _environment_value, _platform_xbox,
		"No longer used. A devkit gets 64 MB from the XBE's own flag now, set\n"
		"with tools/xbox_package.py --devkit-64mb." },
	{ "console.large_caches", _config_boolean, "false", NULL, _environment_value, _platform_xbox,
		"No longer used. A console with 128 MB or more gets the larger caches\n"
		"on its own now (console.memory_class)." },
};

#define NUMBER_OF_CONFIG_SETTINGS (sizeof(config_settings) / sizeof(config_settings[0]))

/* The first line of the block before the Advanced part of a new file
(config_default_text). A setting added to the section before it goes above
it (config_add_missing). */
#define CONFIG_ADVANCED_MARK "# ---- Advanced"

/* The file's sections, in the order a new file has them, with the short
note written under each one's [header]. The advanced ones come last, after
the Advanced block. A section not listed here goes before them. */
static const struct
{
	const char *name;
	int advanced;
	const char *intro;
} config_sections[] =
{
	{ "display", 0,
		"The picture and what shows on screen. Video Setup in the menus\n"
		"changes many of these. The first few are the ones most people change." },
	{ "tuning", 1, "Frame presentation on supported renderers." },
	{ "audio", 0,
		"Volumes, the sound output, surround and Headphone 3D. Audio Setup in\n"
		"the menus changes most of these." },
	{ "input", 0,
		"Mouse, touch and gyro aiming. The keys are in [controls]." },
	{ "controls", 0,
		"Keyboard and mouse controls. Settings > Controls Setup changes them.\n"
		"Each control takes up to two inputs, separated by a comma, like\n"
		"\"F, Mouse 4\". Keys use their US keyboard names, like \"W\", \"Space\",\n"
		"\"Left Ctrl\" or \"F1\". The mouse has \"Mouse Left\", \"Mouse Right\",\n"
		"\"Mouse Middle\", \"Mouse 4\", \"Mouse 5\", \"Wheel\", \"Wheel Up\" and\n"
		"\"Wheel Down\". Leave a control empty for none." },
#ifdef HALO_CAPTURE
	{ "clips", 0,
		"Video clips of the last moments of a game (F10)." },
#endif
	{ "chat", 0,
		"The text chat you see and send. The chat rules for games you host are\n"
		"in [network]." },
#ifdef HALO_GUIDE
	{ "delta", 0,
		"The Delta Guide, which opens over the menus or a game (F3), and its\n"
		"party." },
#endif
	{ "campaign", 0, "Local campaign rules for new levels." },
	{ "game", 0,
		"How games play. The bomb settings are for Bomb and Grifball games you\n"
		"host." },
	{ "bots", 0,
		"Computer players in the local (split screen) games you host." },
#if defined(HALO_HALO2)
	{ "halo2", 0,
		"Halo 2 mode's own." },
	{ "halo3", 0,
		"Halo 3 mode's own." },
#endif
#if HALO_MPBOTS
	{ "mpbots", 0,
		"Computer players (bots) in split screen games and the system link\n"
		"games you host. Off by default." },
#endif
#ifndef HALO_CONSOLE_NO_NETWORK_TEST
	{ "films", 0,
		"Films of your last games, beside your saves." },
#endif
	{ "network", 0,
#ifdef HALO_SERVER
		"Internet play, the Server Browser, the game list and Delta Stats. Most\n"
		"servers never need the ones near the end." },
#else
		"Online play, hosting, co-op and the game list. Network Setup and\n"
		"Server Setup in the menus change many of these. Most people never\n"
		"need the ones near the end." },
#endif
	{ "launcher", 0,
		"The setup screen that can open before the game." },
	{ "update", 0,
		"Checking for new versions." },
	{ "discord", 0,
		"What Discord shows while you play." },
	{ "maps", 0,
		"Downloading the Custom Edition maps a game needs: from other players\n"
		"and seed boxes (BitTorrent), then the map archives." },
	{ "crash_reports", 0,
		"Crash reports." },
	{ "server", 0,
		"OpenCE's dedicated server (halo --server). Only the server reads these." },
	{ "streamer", 0,
		"Streamer mode: hiding offensive words from other players, maps and mods." },
	{ "paths", 0,
		"Where Fractum Halo finds and keeps its files. Leave these empty unless\n"
		"you moved something." },
	{ "data", 0,
		"Where the first start downloads Halo's maps from." },
	{ "performance", 0,
		"The console's processor speed." },
	{ "debug", 1,
		"Logs, test scripts and renderer checks." },
	{ "console", 1,
		"The consoles' own settings: the network's security, memory, logs and\n"
		"tests." },
};

#define NUMBER_OF_CONFIG_SECTIONS (sizeof(config_sections) / sizeof(config_sections[0]))

#if defined(HALO_ANDROID) && !defined(HALO_BROWSER)
#define CONFIG_BUILD_PLATFORM _platform_android
#elif defined(HALO_WEB)
#define CONFIG_BUILD_PLATFORM (_platform_desktop | _platform_web)
#elif defined(HALO_XBOX_CONSOLE)
#define CONFIG_BUILD_PLATFORM _platform_xbox
#elif defined(HALO_CONSOLE_GL_LAYER) && defined(_WIN32)
#define CONFIG_BUILD_PLATFORM (_platform_desktop | _platform_windows | _platform_console_gl)
#elif defined(HALO_CONSOLE_GL_LAYER)
#define CONFIG_BUILD_PLATFORM (_platform_desktop | _platform_console_gl)
#elif defined(_WIN32)
#define CONFIG_BUILD_PLATFORM (_platform_desktop | _platform_windows)
#else
#define CONFIG_BUILD_PLATFORM _platform_desktop
#endif

/* a dedicated server (server.enabled, --server, HALO_SERVER: decided as the
file is read): its settings are written into the file too */
static int config_server_mode;
/* a run that only answers its command line (--version...): nothing written */
static int config_answer_only;
/* halo --probe [<invite>]: a list site's look at a game (network_test.c's
"probe"), headless (port, this fork: unused where the command line is not
read, as on Android) */
__attribute__((unused)) static int config_probe_mode;
#define CONFIG_PLATFORM (CONFIG_BUILD_PLATFORM | (config_server_mode ? _platform_server : 0))

/* Legacy keys stay readable. For current settings, a new file has it, and an
older one gets it when it is missing (config_add_missing). Every one of the
build's is, but on the dedicated server only those it reads
(_platform_server) */
static int config_setting_written(const struct config_setting *setting)
{
#ifdef HALO_SERVER
	if (!(setting->platforms & _platform_server))
		return 0;
#endif
	return !(setting->platforms & (_platform_old | _platform_when_used | _platform_unlisted)) && (setting->platforms & CONFIG_PLATFORM) != 0;
}

struct config_value
{
	int boolean;
	long integer;
	double real;
	char *string;
};

static struct config_value config_values[NUMBER_OF_CONFIG_SETTINGS];
/* a title's value for this session (config_override, title_overrides.c),
read in place of config_values' while it stands; and the Settings row's note
for it. The player's value and config.toml are left as they are */
static int config_overridden[NUMBER_OF_CONFIG_SETTINGS];
static struct config_value config_override_values[NUMBER_OF_CONFIG_SETTINGS];
static const char *config_override_notes[NUMBER_OF_CONFIG_SETTINGS];
/* whether the file or the environment gives the setting a value */
static int config_given[NUMBER_OF_CONFIG_SETTINGS];
/* Milenko, ChupathingyCE #1484. Track this session's explicit choices
 * separately from config_chosen's original file/environment snapshot.
 * Positive selects a value, negative returns to the default. */
static signed char config_touched[NUMBER_OF_CONFIG_SETTINGS];
/* the settings an existing file would see change with this version's
defaults, until the player is asked (config_find_new_defaults): 1 for one
that follows the default (commented out, or not there), 2 for one that an
older version wrote as a value beside the commented one; and the old
default each had, as written */
static int config_pending[NUMBER_OF_CONFIG_SETTINGS];
static const char *config_pending_old[NUMBER_OF_CONFIG_SETTINGS];
static int config_loaded = 0;
#ifndef HALO_CONSOLE_NO_UPDATER
/* update.auto as the file or the environment gave it, in a packaged
install, where update.auto itself is off (config_load) */
static int packaged_update_check = 1;
#endif
static pthread_mutex_t config_lock = PTHREAD_MUTEX_INITIALIZER;

/* ---------- the command line */

#if !defined(HALO_ANDROID) && !defined(HALO_WEB)
/* whether the command line has the argument name ("--server"), and with
value, the one after it (or after "=": --config=<path>) */
#ifdef HALO_OPENXR
static int config_vr_command_line;
#endif

static int config_argument(const char *name, char *value, size_t size)
{
	char text[1024];
	size_t length = strlen(name);
	int index;

	for (index = 1; posix_command_line_argument(index, text, (posix_ulong)sizeof(text)); index++)
	{
		if (!strcmp(text, name))
			return !value || posix_command_line_argument(index + 1, value, (posix_ulong)size);
		if (value && !strncmp(text, name, length) && text[length] == '=')
		{
			snprintf(value, size, "%s", text + length + 1);
			return 1;
		}
	}
	return 0;
}

/* Startup needs the same decision before reading settings or opening logs. */
int config_discovery_query(void)
{
	return config_argument("--spark-capabilities", NULL, 0) || config_argument("--spark-check-map", NULL, 0) ||
		config_argument("--spark-check-campaign", NULL, 0) || config_argument("--halo2-check-map", NULL, 0) ||
		config_argument("--halo3-check-map", NULL, 0) ||
		config_argument("--spark-authoring", NULL, 0);
}
#endif

/* ---------- the file */

int platform_packaged(void)
{
#if defined(HALO_ANDROID) || defined(HALO_XBOX_CONSOLE)
	return 0;
#else
	static int packaged = -1;

	if (packaged < 0)
	{
		char path[1100];
		SDL_PathInfo information;

		packaged = packaged_install_marked(getenv("HALO_PACKAGED"),
			packaged_install_file_path(path, sizeof(path), SDL_GetBasePath()) &&
			SDL_GetPathInfo(path, &information) && information.type == SDL_PATHTYPE_FILE);
	}
	return packaged;
#endif
}

#if defined(__linux__) && !defined(HALO_ANDROID) && !defined(HALO_XBOX_CONSOLE)
/* An AppImage (which sets APPIMAGE) runs from its own file, mounted
read-only, and a packaged install (packaged_install.h) from a folder its
player cannot write: their data and settings go in the save root's usual
place (save_folder.c), or a test's HALO_SAVE_ROOT. So do those of a game in
any folder it cannot write, but what that folder has of its own is kept
where it is: setup is the entry, in any case, that keeps one kind of file
there ("maps" for the data and the logs, "config.toml" for the settings).
A read-only copy with maps/ and no config.toml (an administrator's
/opt folder) keeps its maps and its settings now go home, where they can be
saved; one with config.toml and no maps/ keeps its settings and copies the
maps home. One with both, or a folder the game can write, is as before. */
static int linux_home_folder(char *path, unsigned long size, const char *setup)
{
	const char *appimage = getenv("APPIMAGE");
	const char *save_root = getenv("HALO_SAVE_ROOT");
	const char *data_home = getenv("XDG_DATA_HOME");
	const char *home = getenv("HOME");
	const char *base = SDL_GetBasePath();
	int writable = !base || !*base || access(base, W_OK) == 0;
	char found[256];

	if (!packaged_install_files_in_home(appimage && *appimage, platform_packaged(), writable,
			writable || posix_find_entry_case_insensitive(base, setup, found, sizeof(found))))
	{
		return 0;
	}
	if (save_root && *save_root)
		snprintf(path, (size_t)size, "%s", save_root);
	else if (data_home && *data_home)
		snprintf(path, (size_t)size, "%s/chupathingyce", data_home);
	else if (home && *home)
		snprintf(path, (size_t)size, "%s/.local/share/chupathingyce", home);
	else
		return 0;
	SDL_CreateDirectory(path);
	return 1;
}
#endif

int platform_app_folder(char *path, unsigned long size)
{
#if defined(__APPLE__) && !defined(HALO_XBOX_CONSOLE)
	const char *base = SDL_GetBasePath();
	const char *home = getenv("HOME");

	if (!base || !strstr(base, ".app/Contents/") || !home || !*home)
		return 0;
	snprintf(path, (size_t)size, "%s/Library/Application Support/ChupathingyCE", home);
	SDL_CreateDirectory(path);
	return 1;
#elif defined(__linux__) && !defined(HALO_ANDROID) && !defined(HALO_XBOX_CONSOLE)
	/* (the data and the logs: a read-only folder's own maps/ kept where it
	is; config_path asks for config.toml the same way) */
	return linux_home_folder(path, size, "maps");
#else
	(void)path;
	(void)size;
	return 0;
#endif
}

static void config_path(char *path, size_t size)
{
#ifdef HALO_BROWSER
	snprintf(path, size, "/storage/config.toml");
	return;
#endif
#if !defined(HALO_ANDROID) && !defined(HALO_XBOX_CONSOLE)
	char folder[1024];
#endif
#if defined(__APPLE__) && !defined(HALO_XBOX_CONSOLE)
	const char *save_root = getenv("HALO_SAVE_ROOT");

	/* (a copy given a save root of its own, a test's, keeps its settings
	there too, not in the player's; a new one is made, so its settings can
	be written) */
	if (save_root && *save_root)
	{
		SDL_CreateDirectory(save_root);
		snprintf(path, size, "%s/config.toml", save_root);
		return;
	}
#endif
#if !defined(HALO_ANDROID) && !defined(HALO_XBOX_CONSOLE)
	/* (the application's folder: not the application, which is signed, or
	the AppImage, which cannot be written) */
#if defined(__linux__)
	/* (on Linux by config.toml, not maps/: a read-only folder's own
	config.toml is read where it is, and without one the settings go where
	they can be saved: linux_home_folder) */
	if (linux_home_folder(folder, sizeof(folder), "config.toml"))
#else
	if (platform_app_folder(folder, sizeof(folder)))
#endif
	{
		snprintf(path, size, "%s/config.toml", folder);
		return;
	}
#endif
#if defined(HALO_XBOX_CONSOLE)
	/* beside default.xbe */
	snprintf(path, size, "d:\\config.toml");
#elif defined(HALO_ANDROID) || defined(HALO_WEB) || defined(HALO_CONSOLE_CONFIG_IN_DATA_ROOT)
	/* the data folder, which the app names (port/android/host/host_main.c;
	in OpenCE's web build, port/web/src/web_main.c), or a console's launch
	script (the Steam Link's, on its USB stick: the box puts the app back as
	it was each time it boots with the package on the stick, and anything
	beside the executable with it) */
	const char *root = getenv("HALO_DATA_ROOT");

	snprintf(path, size, "%s/config.toml", root && *root ? root : ".");
#else
	/* HALO_CONFIG_FILE or --config <path> (a dedicated server's instance's
	own), else the executable's folder's, with its separator */
#ifdef _WIN32
	/* The narrow CRT environment uses the system code page. SDL file
	 * operations and the Windows settings publisher both expect UTF-8. */
	const char *file = SDL_getenv("HALO_CONFIG_FILE");
#else
	const char *file = getenv("HALO_CONFIG_FILE");
#endif
	const char *base;

	if (file && *file)
	{
		if ((size_t)snprintf(path, size, "%s", file) >= size && size)
			path[0] = 0;
		return;
	}
	if (config_argument("--config", path, size) && *path)
		return;
	base = SDL_GetBasePath();
	snprintf(path, size, "%sconfig.toml", base ? base : "");
#endif
}

/* the consoles that write config.toml through the C runtime's files and
put it in place with config_console_replace: the original Xbox and the
Switch (HALO_XBOX_CONSOLE), and the 360, whose platform layer's fopen,
rename and remove take its own paths (warthog-360's
halo_xbox360_file_names.h) and whose rename won't replace a file */
#if defined(HALO_XBOX_CONSOLE) || defined(HALO_XBOX360_CONSOLE)
#define CONFIG_CONSOLE_FILES
#endif

#ifdef CONFIG_CONSOLE_FILES
/* a finished config.toml.new put in place on a console, whose rename may
not replace a file: the old file is moved aside to config.toml.old first,
the new one renamed in, and only then the old one removed. 1 when it is in
place; 0 when the old file could not be moved aside (it is still there,
and the new one can go); -1 when the new one could not be renamed in after
it (the old file is put back, and the new one is kept). config.toml.old
beside config.toml.new is what shows the new one was finished:
config_console_recover */
static int config_console_replace(const char *path, const char *temporary)
{
	char old[1100];

	if (rename(temporary, path) == 0)
		return 1;
	snprintf(old, sizeof(old), "%s.old", path);
	remove(old);
	if (rename(path, old) != 0)
		return 0;
	if (rename(temporary, path) != 0)
	{
		rename(old, path);
		return -1;
	}
	remove(old);
	return 1;
}

/* config.toml missing: a write that stopped in config_console_replace.
With config.toml.old there, config.toml.new was finished before the old
file was moved aside, so it takes the old one's place; without a .new the
old one goes back. A config.toml.new alone (the first write, cut short)
may be part of a file and is left alone */
static void config_console_recover(const char *path)
{
	char temporary[1100];
	char old[1100];
	FILE *file;

	snprintf(old, sizeof(old), "%s.old", path);
	file = fopen(old, "rb");
	if (!file)
		return;
	fclose(file);
	snprintf(temporary, sizeof(temporary), "%s.new", path);
	if (rename(temporary, path) == 0)
		remove(old);
	else
		rename(old, path);
}
#endif

/* the whole file, NUL terminated, or NULL; free() it */
static char *config_read_file(const char *path, size_t *size)
{
#if defined(HALO_ARM64_GUEST) || defined(CONFIG_CONSOLE_FILES)
	FILE *file = fopen(path, "rb");
	char *text = NULL;
	long length;

#ifdef CONFIG_CONSOLE_FILES
	/* (a write that stopped part way through putting the new file in place) */
	if (!file)
	{
		config_console_recover(path);
		file = fopen(path, "rb");
	}
#endif
	if (!file)
		return NULL;
	if (fseek(file, 0, SEEK_END) == 0 && (length = ftell(file)) >= 0 && fseek(file, 0, SEEK_SET) == 0)
	{
		text = malloc((size_t)length + 1);
		if (text && fread(text, 1, (size_t)length, file) == (size_t)length)
		{
			text[length] = 0;
			*size = (size_t)length;
		}
		else
		{
			free(text);
			text = NULL;
		}
	}
	fclose(file);
	return text;
#else
	/* SDL's, for UTF-8 paths on Windows */
	void *data = SDL_LoadFile(path, size);
	char *text;

	if (!data)
		return NULL;
	text = malloc(*size + 1);
	if (text)
	{
		memcpy(text, data, *size);
		text[*size] = 0;
	}
	SDL_free(data);
	return text;
#endif
}

/* A missing settings file can be initialized. An unreadable file cannot.
 * Leave config_file_read and binary consumers on the ordinary SDL path. */
static char *config_read_settings(const char *path, size_t *size)
{
#ifdef _WIN32
	posix_ulong expected = 0;
	int state = posix_config_size(path, &expected);
	char *text = state == 1 ? config_read_file(path, size) : NULL;
	if (!state)
	{
		*size = 0;
		return NULL;
	}
	if (!text || *size != expected || memchr(text, 0, *size))
	{
		free(text);
		*size = (size_t)-1;
		platform_log("settings: cannot safely read %s. Check file access and UTF-8 text. File left unchanged.", path);
		return NULL;
	}
	return text;
#else
	return config_read_file(path, size);
#endif
}

/* Flush a complete file before replacement. Windows uses a private
 * temporary and publishes first-run defaults only if still absent. */
static int config_write_file(const char *path, const char *text, int create_only)
{
#if defined(_WIN32) && !defined(CONFIG_CONSOLE_FILES) && !defined(HALO_CONSOLE)
	int written = posix_config_publish(path, text, (posix_ulong)strlen(text), create_only);
	if (written && config_server_mode)
		posix_server_private_file(path);
	return written;
#else
	(void)create_only;
	char temporary[1100];
	size_t length = strlen(text);
	int written;

	if ((size_t)snprintf(temporary, sizeof(temporary), "%s.new", path) >= sizeof(temporary))
		return 0;
	/* (port, this fork: the Android guest's, which has no SDL files, and the
	console's) */
#if defined(HALO_ARM64_GUEST) || defined(CONFIG_CONSOLE_FILES)
	{
		FILE *file = fopen(temporary, "wb");

		if (!file)
			return 0;
		written = fwrite(text, 1, length, file) == length && fflush(file) == 0;
#if defined(HALO_ARM64_GUEST) || defined(HALO_SWITCH_CONSOLE)
		/* (on the Switch, leaving the game is _exit, which does not flush the
		card; without a commit here a setting is kept for this run and gone
		on the next. A file system that cannot sync still gets the rename) */
		if (written)
			fsync(fileno(file));
#endif
		written = fclose(file) == 0 && written;
	}
#ifdef CONFIG_CONSOLE_FILES
	if (written)
	{
		int placed = config_console_replace(path, temporary);

		/* (a finished new file that could not be put in place is kept:
		config_console_recover) */
		if (placed < 0)
			return 0;
		written = placed > 0;
	}
#else
	written = written && rename(temporary, path) == 0;
#endif
	if (!written)
		remove(temporary);
#ifdef HALO_SWITCH_CONSOLE
	if (written)
		host_storage_commit();
#endif
	return written;
#elif defined(HALO_CONSOLE)
	/* (the Wii U, on the shared GL layer: warthog-wiiu's SDL stand-in,
	wiiu_sdl.c, has SDL_SaveFile alone. Written in place there until it has
	SDL_IOFromFile, SDL_FlushIO and SDL_RenamePath too) */
	(void)temporary;
	(void)written;
	return SDL_SaveFile(path, text, length);
#else
	{
		/* (SDL's files, for UTF-8 paths on Windows; SDL_FlushIO is fdatasync,
		or FlushFileBuffers on Windows) */
		SDL_IOStream *stream = SDL_IOFromFile(temporary, "wb");

		if (!stream)
			return 0;
		written = SDL_WriteIO(stream, text, length) == length;
		if (written)
			written = SDL_FlushIO(stream); /* keep the old file if flushing fails */
		written = SDL_CloseIO(stream) && written;
	}
	written = written && SDL_RenamePath(temporary, path);
	if (!written)
		SDL_RemovePath(temporary);
#if !defined(HALO_ANDROID) && !defined(HALO_WEB)
	/* (port, this fork: a dedicated server's holds its passwords: its user's
	to read alone) */
	if (written && config_server_mode)
		posix_server_private_file(path);
#endif
	return written;
#endif
#endif
}

/* the file's layout: 2 writes a setting at its default commented out (1,
before config_version, wrote every value, which kept a default a later
version changed) */
#define CONFIG_VERSION 2
/* the defaults the game has asked about (game.defaults_answered): 1, the
ones of v0.8.0; 2, network.tunnel_port's 2302 (v0.8.1b); 3, a game you host
starting alone (game.start_with_one_player); 4, Headphone 3D on; 5, the
Xbox's multiplayer by default (v0.9.0: no names above heads, no follow
camera, no team changes in games you host). (Port, this fork: not
ChupathingyCE's 6, as this fork already defaults to the Xbox resampler.) A file
answered for an earlier generation is asked about the later ones only */
#define CONFIG_DEFAULTS_GENERATION 5
#define CONFIG_VERSION_LINE "config_version = 2\n"
#define CONFIG_VERSION_LINES "# Fractum Halo uses this line to update the file. Leave it as it is.\n" CONFIG_VERSION_LINE
#define CONFIG_VERSION_TEXT "\n" CONFIG_VERSION_LINES

struct config_text
{
	char *buffer;
	size_t length, capacity;
};

static void config_append(struct config_text *text, const char *string)
{
	size_t length = strlen(string);

	if (text->length + length + 1 > text->capacity)
	{
		size_t capacity = (text->capacity ? text->capacity : 4096) * 2 + length;
		char *buffer = realloc(text->buffer, capacity);

		if (!buffer)
			return;
		text->buffer = buffer;
		text->capacity = capacity;
	}
	memcpy(text->buffer + text->length, string, length + 1);
	text->length += length;
}

/* the first length characters of text, as a string of their own */
static char *config_copy(const char *text, size_t length)
{
	char *copy = malloc(length + 1);

	if (copy)
	{
		memcpy(copy, text, length);
		copy[length] = 0;
	}
	return copy;
}

/* the line's key, if it is "key = ..." (after spaces), in key */
static int config_line_key(const char *line, const char *end, const char *key)
{
	size_t length = strlen(key);

	while (line < end && (*line == ' ' || *line == '\t'))
		line++;
	if ((size_t)(end - line) <= length || strncmp(line, key, length) != 0)
		return 0;
	line += length;
	while (line < end && (*line == ' ' || *line == '\t'))
		line++;
	return line < end && *line == '=';
}

/* the section the line opens, if it is "[section]" (after spaces) */
static int config_line_section(const char *line, const char *end, char *section, size_t size)
{
	const char *close;

	while (line < end && (*line == ' ' || *line == '\t'))
		line++;
	if (line >= end || *line != '[')
		return 0;
	close = memchr(line, ']', (size_t)(end - line));
	if (!close || (size_t)(close - line - 1) >= size)
		return 0;
	memcpy(section, line + 1, (size_t)(close - line - 1));
	section[close - line - 1] = 0;
	return 1;
}

/* the line's key, if it is a setting written at its default, "# key = ..."
(config_append_setting) */
static int config_line_commented_key(const char *line, const char *end, const char *key)
{
	while (line < end && (*line == ' ' || *line == '\t'))
		line++;
	return line < end && *line == '#' && config_line_key(line + 1, end, key);
}

/* one setting as the file holds it: its comment, and its key at the
default, commented out, so that it follows the default of whichever version
reads the file until the player chooses a value (config_write) */
static void config_append_setting(struct config_text *text, const struct config_setting *setting)
{
	const char *dot = strchr(setting->name, '.');
	const char *line;
	char buffer[256];

	config_append(text, "\n");
	for (line = setting->comment; *line;)
	{
		size_t length = strcspn(line, "\n");

		snprintf(buffer, sizeof(buffer), "# %.*s\n", (int)length, line);
		config_append(text, buffer);
		line += length;
		if (*line)
			line++;
	}
#if (!defined(HALO_ANDROID) || defined(HALO_BROWSER)) && !defined(HALO_XBOX_CONSOLE) && !defined(HALO_WIIU_CONSOLE) && \
	!defined(HALO_XBOX360_CONSOLE)
	/* (Android apps and the consoles have no environment to set, and a
	setting without a variable has no line) */
	if (setting->environment)
	{
		switch (setting->environment_style)
		{
		case _environment_value:
			snprintf(buffer, sizeof(buffer), "# (one run: %s=<value>)\n", setting->environment);
			break;
		case _environment_set_is_true:
			snprintf(buffer, sizeof(buffer), "# (one run: %s=1 turns it on)\n", setting->environment);
			break;
		case _environment_set_is_false:
			snprintf(buffer, sizeof(buffer), "# (one run: %s=1 turns it off)\n", setting->environment);
			break;
		}
		config_append(text, buffer);
	}
#endif
	snprintf(buffer, sizeof(buffer), "# %s = %s\n", dot + 1, setting->default_value);
	config_append(text, buffer);
}

/* the top of a new file: what it is, how to change a setting by hand and
how to go back to the defaults */
#if defined(HALO_XBOX_CONSOLE)
#define CONFIG_FILE_HEADER \
	"# Fractum Halo settings\n" \
	"#\n" \
	"# This file holds Fractum Halo's settings. It sits next to default.xbe.\n" \
	"# The menus change many of them, so you rarely need to edit it.\n" \
	"#\n" \
	"# Each setting has a short note above it. A line that starts with # does\n" \
	"# nothing. A setting you haven't changed is shown commented out at its\n" \
	"# default, and it follows the default of each new version.\n" \
	"#\n" \
	"# To change a setting by hand:\n" \
	"#   1. Remove the \"# \" at the start of its line.\n" \
	"#   2. Change the value. Text goes in quotes. true, false and numbers don't.\n" \
	"#   3. Save the file and restart Fractum Halo.\n" \
	"#\n" \
	"# To undo a change, put the \"# \" back. To go back to all the defaults,\n" \
	"# delete this file. Fractum Halo writes a new one the next time it starts.\n" \
	"#\n" \
	"# The sections after the Advanced note at the end are for testing and\n" \
	"# support.\n"
#elif defined(HALO_SERVER)
#define CONFIG_FILE_HEADER \
	"# Fractum Halo server settings\n" \
	"#\n" \
	"# This file holds the dedicated server's settings: internet play, the\n" \
	"# game list, Delta Stats, the Bomb and Grifball games, its folders and\n" \
	"# its logs. The server's own settings, like its name, players, chat and\n" \
	"# team changes, are in admin/settings.toml in the data folder. sv_set and\n" \
	"# the control panel change those.\n" \
	"#\n" \
	"# The game's settings a server has no use for, like the display, sound\n" \
	"# and controls, are not in this file. An older file that has them still\n" \
	"# works as before.\n" \
	"#\n" \
	"# Each setting has a short note above it. A line that starts with # does\n" \
	"# nothing. A setting you haven't changed is shown commented out at its\n" \
	"# default, and it follows the default of each new version.\n" \
	"#\n" \
	"# To change a setting by hand:\n" \
	"#   1. Remove the \"# \" at the start of its line.\n" \
	"#   2. Change the value. Text goes in quotes. true, false and numbers don't.\n" \
	"#   3. Save the file and restart the server.\n" \
	"#\n" \
	"# To undo a change, put the \"# \" back. To go back to all the defaults,\n" \
	"# delete this file. The server writes a new one the next time it starts.\n" \
	"#\n" \
	"# Each setting's note also names an environment variable. Set it to\n" \
	"# change the setting for one run. It wins over this file.\n" \
	"#\n" \
	"# The sections after the Advanced note at the end are for testing and\n" \
	"# support.\n"
#elif defined(HALO_ANDROID) && !defined(HALO_BROWSER)
#define CONFIG_FILE_HEADER \
	"# Fractum Halo settings\n" \
	"#\n" \
	"# This file holds Fractum Halo's settings. The menus change many of them,\n" \
	"# so you rarely need to edit it.\n" \
	"#\n" \
	"# Each setting has a short note above it. A line that starts with # does\n" \
	"# nothing. A setting you haven't changed is shown commented out at its\n" \
	"# default, and it follows the default of each new version.\n" \
	"#\n" \
	"# To change a setting by hand:\n" \
	"#   1. Remove the \"# \" at the start of its line.\n" \
	"#   2. Change the value. Text goes in quotes. true, false and numbers don't.\n" \
	"#   3. Save the file and restart Fractum Halo.\n" \
	"#\n" \
	"# To undo a change, put the \"# \" back. To go back to all the defaults,\n" \
	"# delete this file. Fractum Halo writes a new one the next time it starts.\n" \
	"#\n" \
	"# The sections after the Advanced note at the end are for testing and\n" \
	"# support.\n"
#else
#define CONFIG_FILE_HEADER \
	"# Fractum Halo settings\n" \
	"#\n" \
	"# This file holds Fractum Halo's settings. The setup screen and the menus\n" \
	"# change most of them, so you rarely need to edit it.\n" \
	"#\n" \
	"# Each setting has a short note above it. A line that starts with # does\n" \
	"# nothing. A setting you haven't changed is shown commented out at its\n" \
	"# default, and it follows the default of each new version.\n" \
	"#\n" \
	"# To change a setting by hand:\n" \
	"#   1. Remove the \"# \" at the start of its line.\n" \
	"#   2. Change the value. Text goes in quotes. true, false and numbers don't.\n" \
	"#   3. Save the file and restart Fractum Halo.\n" \
	"#\n" \
	"# To undo a change, put the \"# \" back. To go back to all the defaults,\n" \
	"# delete this file. Fractum Halo writes a new one the next time it starts.\n" \
	"#\n" \
	"# Each setting's note also names an environment variable. Set it to\n" \
	"# change the setting for one run. It wins over this file.\n" \
	"#\n" \
	"# The sections after the Advanced note at the end are for testing and\n" \
	"# support.\n"
#endif

/* the block before the Advanced part (CONFIG_ADVANCED_MARK first) */
#define CONFIG_ADVANCED_TEXT \
	"\n" \
	CONFIG_ADVANCED_MARK " ----\n" \
	"#\n" \
	"# Everything below is for testing and support. You don't need it to\n" \
	"# play. Change these only when a developer or a bug report asks you to.\n"

/* whether the section is one of this build's: it has a setting for it */
static int config_section_used(const char *section)
{
	size_t index, length = strlen(section);

	for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
	{
		if (config_setting_written(&config_settings[index]) &&
			!strncmp(config_settings[index].name, section, length) && config_settings[index].name[length] == '.')
		{
			return 1;
		}
	}
	return 0;
}

/* a section of a new file: its header, its note, and its settings in the
table's order */
static void config_append_section(struct config_text *text, const char *section, const char *intro)
{
	size_t index, length = strlen(section);
	char buffer[256];
	const char *line;

	snprintf(buffer, sizeof(buffer), "\n[%s]\n", section);
	config_append(text, buffer);
	for (line = intro ? intro : ""; *line;)
	{
		size_t line_length = strcspn(line, "\n");

		snprintf(buffer, sizeof(buffer), "# %.*s\n", (int)line_length, line);
		config_append(text, buffer);
		line += line_length;
		if (*line)
			line++;
	}
	for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
	{
		const struct config_setting *setting = &config_settings[index];

		if (config_setting_written(setting) && !strncmp(setting->name, section, length) &&
			setting->name[length] == '.')
		{
			config_append_setting(text, setting);
		}
	}
}

/* whether the section is in config_sections */
static int config_section_listed(const char *section, size_t length)
{
	size_t index;

	for (index = 0; index < NUMBER_OF_CONFIG_SECTIONS; index++)
	{
		if (strlen(config_sections[index].name) == length && !strncmp(config_sections[index].name, section, length))
			return 1;
	}
	return 0;
}

/* the file with every setting of this build at its default: the sections in
config_sections' order, the advanced ones last after their block, so that
each section is written once */
static char *config_default_text(void)
{
	struct config_text text = { NULL, 0, 0 };
	size_t index;
	int advanced;

	config_append(&text, CONFIG_FILE_HEADER CONFIG_VERSION_TEXT);
	for (advanced = 0; advanced <= 1; advanced++)
	{
		int block_written = 0;

		/* (a section not listed: before the advanced ones) */
		if (advanced)
		{
			char section[64] = "";

			for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
			{
				const struct config_setting *setting = &config_settings[index];
				const char *dot = strchr(setting->name, '.');
				size_t length = dot ? (size_t)(dot - setting->name) : 0;

				if (!dot || !config_setting_written(setting) || length >= sizeof(section) ||
					config_section_listed(setting->name, length))
				{
					continue;
				}
				/* (each such section once: written at its first setting) */
				{
					size_t earlier;
					int seen = 0;

					for (earlier = 0; earlier < index && !seen; earlier++)
					{
						seen = config_setting_written(&config_settings[earlier]) &&
							!strncmp(config_settings[earlier].name, setting->name, length + 1);
					}
					if (seen)
						continue;
				}
				snprintf(section, sizeof(section), "%.*s", (int)length, setting->name);
				config_append_section(&text, section, NULL);
			}
		}
		for (index = 0; index < NUMBER_OF_CONFIG_SECTIONS; index++)
		{
			if (config_sections[index].advanced != advanced || !config_section_used(config_sections[index].name))
				continue;
			if (advanced && !block_written)
			{
				config_append(&text, CONFIG_ADVANCED_TEXT);
				block_written = 1;
			}
			config_append_section(&text, config_sections[index].name, config_sections[index].intro);
		}
	}
	return text.buffer;
}

/* whether text has the setting's line in its section: as a value, or (with
commented) also commented out at its default */
static int config_text_has_key(const char *text, const char *name, int commented)
{
	const char *dot = strchr(name, '.');
	char section[64], current[64] = "";
	const char *line;

	snprintf(section, sizeof(section), "%.*s", (int)(dot - name), name);
	for (line = text; *line;)
	{
		const char *end = line + strcspn(line, "\n");

		if (!config_line_section(line, end, current, sizeof(current)) && !strcmp(current, section) &&
			(config_line_key(line, end, dot + 1) || (commented && config_line_commented_key(line, end, dot + 1))))
		{
			return 1;
		}
		line = *end ? end + 1 : end;
	}
	return 0;
}

/* the settings of this build that text (the file, parsed as table) lacks,
neither a value nor commented out at a default, added to it in their
sections (commented out), keeping the rest as it is: a newer version's
settings appear in an older file. Returns the new text, or NULL if nothing
was missing */
static char *config_add_missing(const char *text, toml_datum_t table)
{
	char *result = NULL;
	size_t index;

	for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
	{
		const struct config_setting *setting = &config_settings[index];
		const char *dot = strchr(setting->name, '.');
		const char *current = result ? result : text;
		struct config_text block = { NULL, 0, 0 };
		struct config_text updated = { NULL, 0, 0 };
		char header[40];
		const char *line;
		const char *insert = NULL;

		if (!config_setting_written(setting) || !dot || toml_seek(table, setting->name).type != TOML_UNKNOWN ||
			config_pending[index] || config_text_has_key(current, setting->name, 1))
			continue;
		snprintf(header, sizeof(header), "[%.*s]", (int)(dot - setting->name), setting->name);
		/* the end of the section's last line that is not blank */
		for (line = current; *line; )
		{
			const char *start = line;
			size_t length = strcspn(line, "\n");

			while (*start == ' ' || *start == '\t')
				start++;
			/* (the Advanced block before the next section is not this one's) */
			if (insert && (*start == '[' || !strncmp(start, CONFIG_ADVANCED_MARK, strlen(CONFIG_ADVANCED_MARK))))
				break;
			if (!insert && !strncmp(start, header, strlen(header)))
				insert = line + length;
			else if (insert && start < line + length && *start != '\r')
				insert = line + length;
			line += length;
			if (*line)
				line++;
		}
		if (insert)
		{
			if (*insert)
				insert++;
			config_append_setting(&block, setting);
		}
		else
		{
			/* no such section: a new one at the end */
			insert = current + strlen(current);
			config_append(&block, current[0] && insert[-1] != '\n' ? "\n\n" : "\n");
			config_append(&block, header);
			config_append(&block, "\n");
			config_append_setting(&block, setting);
		}
		if (!block.buffer)
			continue;
		{
			char *before = config_copy(current, (size_t)(insert - current));

			if (before)
				config_append(&updated, before);
			free(before);
		}
		if (insert > current && insert[-1] != '\n')
			config_append(&updated, "\n");
		config_append(&updated, block.buffer);
		config_append(&updated, insert);
		free(block.buffer);
		if (updated.buffer)
		{
			free(result);
			result = updated.buffer;
			platform_log("settings: added %s (new in this version) at its default", setting->name);
		}
	}
	return result;
}

static int config_line_section(const char *line, const char *end, char *section, size_t size);

/* text from start to end, appended */
static void config_append_range(struct config_text *text, const char *start, const char *end)
{
	char *copy = config_copy(start, (size_t)(end - start));

	if (copy)
		config_append(text, copy);
	free(copy);
}

/* a file with a section twice, which TOML refuses (the defaults of the
versions from 2026-10-10 had a second [display] after [game]): each
section's later parts moved to the end of its first, the rest kept as it
is. Returns the new text, or NULL if no section is there twice */
static char *config_join_sections(const char *text)
{
	enum { PARTS_MAXIMUM = 64 };
	struct
	{
		char name[64];
		const char *start, *end;
	} parts[PARTS_MAXIMUM];
	struct config_text joined = { NULL, 0, 0 };
	const char *line;
	const char *first_part = NULL;
	int count = 0, repeated = 0, index, other;

	/* the parts, each from its section's line to the next one's */
	for (line = text; *line; )
	{
		size_t length = strcspn(line, "\n");
		char name[64];

		if (config_line_section(line, line + length, name, sizeof(name)))
		{
			if (count == PARTS_MAXIMUM)
				return NULL;
			if (count)
				parts[count - 1].end = line;
			else
				first_part = line;
			for (other = 0; other < count; other++)
				repeated |= !strcmp(parts[other].name, name);
			strcpy(parts[count].name, name);
			parts[count].start = line;
			count++;
		}
		line += length;
		if (*line)
			line++;
	}
	if (!repeated)
		return NULL;
	parts[count - 1].end = line;

	config_append_range(&joined, text, first_part);
	for (index = 0; index < count; index++)
	{
		for (other = 0; other < index && strcmp(parts[other].name, parts[index].name); other++)
			;
		if (other < index)
			continue;
		config_append_range(&joined, parts[index].start, parts[index].end);
		for (other = index + 1; other < count; other++)
		{
			const char *body;

			if (strcmp(parts[other].name, parts[index].name))
				continue;
			/* (its settings, without its section's line) */
			body = memchr(parts[other].start, '\n', (size_t)(parts[other].end - parts[other].start));
			if (!body)
				continue;
			if (joined.length && joined.buffer[joined.length - 1] != '\n')
				config_append(&joined, "\n");
			config_append_range(&joined, body + 1, parts[other].end);
		}
	}
	return joined.buffer;
}

/* ---------- values */

static int config_text_is_false(const char *text)
{
	char lower[8];
	size_t index;

	for (index = 0; index + 1 < sizeof(lower) && text[index]; index++)
		lower[index] = (char)tolower((unsigned char)text[index]);
	lower[index] = 0;
	return !strcmp(lower, "0") || !strcmp(lower, "false") || !strcmp(lower, "no") || !strcmp(lower, "off");
}

#ifndef HALO_XBOX_CONSOLE
/* whether an environment variable that only has to be set (a
_environment_set_is_*) is: one empty or false is not */
static int config_environment_set(const char *text)
{
	return text[0] && !config_text_is_false(text);
}
#endif

static void config_set_from_text(struct config_value *value, enum config_type type, const char *text)
{
	switch (type)
	{
	case _config_boolean:
		value->boolean = !config_text_is_false(text);
		break;
	case _config_integer:
		value->integer = strtol(text, NULL, 10);
		break;
	case _config_real:
		value->real = strtod(text, NULL);
		break;
	case _config_string:
		/* (the old string is kept, not freed: config_string's callers hold
		its pointer, and Settings writes few, seldom) */
		value->string = strdup(text);
		break;
	}
}

static int config_was_boolean(const char *name);

/* the value in the file, if it is there and of the setting's type */
static void config_set_from_file(struct config_value *value, const struct config_setting *setting,
	toml_datum_t table)
{
	toml_datum_t datum = toml_seek(table, setting->name);
	int wrong_type = 0;

	if (datum.type == TOML_UNKNOWN)
		return;
	switch (setting->type)
	{
	case _config_boolean:
		if (datum.type == TOML_BOOLEAN)
			value->boolean = datum.u.boolean;
		else
			wrong_type = 1;
		break;
	case _config_integer:
		if (datum.type == TOML_INT64)
			value->integer = (long)datum.u.int64;
		else
			wrong_type = 1;
		break;
	case _config_real:
		if (datum.type == TOML_FP64)
			value->real = datum.u.fp64;
		else if (datum.type == TOML_INT64)
			value->real = (double)datum.u.int64;
		else
			wrong_type = 1;
		break;
	case _config_string:
		if (datum.type == TOML_STRING)
		{
			free(value->string);
			value->string = strdup(datum.u.s);
		}
		/* (true or false, as an older version had it: config_old_words) */
		else if (datum.type == TOML_BOOLEAN && config_was_boolean(setting->name))
		{
			free(value->string);
			value->string = strdup(datum.u.boolean ? "true" : "false");
		}
		else
		{
			wrong_type = 1;
		}
		break;
	}
	if (wrong_type)
	{
		static const char *const expected[] = { "true or false", "a whole number", "a number", "a quoted string" };

		platform_log("config.toml line %d: %s should be %s; using %s", datum.lineno, setting->name,
			expected[setting->type], setting->default_value);
	}
}

/* how many times a setting has been written (config_write): readers that
keep a setting watch this, to read it again */
static volatile unsigned long config_change_count;

/* the first setting named twice in this build's table, or its environment
variable twice (a second entry is never read: config_setting_index finds
the first), into name: 1, else 0. tools/test_port_config.py checks every
kind of build has none */
int config_duplicate_setting(char *name, size_t size)
{
	size_t index, other;

	for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
	{
		for (other = index + 1; other < NUMBER_OF_CONFIG_SETTINGS; other++)
		{
			const char *variable = config_settings[index].environment;

			if (strcmp(config_settings[index].name, config_settings[other].name) &&
				(!variable || !config_settings[other].environment ||
				strcmp(variable, config_settings[other].environment)))
			{
				continue;
			}
			snprintf(name, size, "%s", config_settings[other].name);
			return 1;
		}
	}
	return 0;
}

/* Cache only successful lookups into the immutable settings table. A
 * reused input buffer may hold a new key, so always compare its contents.
 * Separate threads never race to update an entry. At most one slot per
 * definition can be filled, leaving an empty terminator for every probe. */
static long config_setting_index(const char *name)
{
	enum { slots = 2 * NUMBER_OF_CONFIG_SETTINGS + 1, recent = 64 };
#ifdef _MSC_VER
	static __declspec(thread) unsigned short cached[slots + recent];
#else
	static __thread unsigned short cached[slots + recent];
#endif
	unsigned int hash = 2166136261u;
	const unsigned char *key = (const unsigned char *)name;
	size_t slot, index;

	/* Preserve the single-compare fast path for repeated literals. */
	unsigned short *guess = &cached[slots + (((size_t)name >> 2) % recent)];
	if (*guess && !strcmp(config_settings[*guess - 1].name, name)) return *guess - 1;
	while (*key) hash = (hash ^ *key++) * 16777619u;
	slot = hash % slots;
	while (cached[slot])
	{
		index = cached[slot] - 1;
		if (!strcmp(config_settings[index].name, name))
		{
			*guess = cached[slot];
			return (long)index;
		}
		if (++slot == slots) slot = 0;
	}
	for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
	{
		if (!strcmp(config_settings[index].name, name))
		{
			*guess = cached[slot] = (unsigned short)(index + 1);
			return (long)index;
		}
	}
	return -1;
}

/* a key in the file that is no setting, likely misspelt or in the wrong
section: said in the log, with the section of a setting of that name */
static void config_report_unknown_key(int line, const char *name)
{
	const char *key = strrchr(name, '.');
	const char *found = NULL;
	size_t index, count = 0;

	key = key ? key + 1 : name;
	for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
	{
		const char *dot = strchr(config_settings[index].name, '.');

		if (dot && !strcmp(dot + 1, key))
		{
			found = config_settings[index].name;
			count++;
		}
	}
	/* (only a name one setting has: the section is then sure) */
	if (count == 1)
	{
		platform_log("config.toml line %d: unknown setting %s, ignored (%s goes under [%.*s])", line, name, key,
			(int)(strchr(found, '.') - found), found);
	}
	else
	{
		platform_log("config.toml line %d: unknown setting %s, ignored", line, name);
	}
}

/* keys in the file that are no setting, likely misspelt */
static void config_report_unknown_keys(toml_datum_t table)
{
	int section_index;

	for (section_index = 0; section_index < table.u.tab.size; section_index++)
	{
		toml_datum_t section = table.u.tab.value[section_index];
		int key_index;

		if (!strcmp(table.u.tab.key[section_index], "config_version"))
			continue;
		if (section.type != TOML_TABLE)
		{
			config_report_unknown_key(section.lineno, table.u.tab.key[section_index]);
			continue;
		}
		for (key_index = 0; key_index < section.u.tab.size; key_index++)
		{
			char name[128];

			snprintf(name, sizeof(name), "%s.%s", table.u.tab.key[section_index], section.u.tab.key[key_index]);
			if (config_setting_index(name) < 0)
				config_report_unknown_key(section.u.tab.value[key_index].lineno, name);
		}
	}
}

/* ---------- older files */

/* the settings whose default an earlier version had otherwise, with that
default as it was written */
static const struct
{
	const char *name;
	const char *default_value;
	/* whether a file of the current layout holding it is moved to the
	current default too (the value was never a choice a player made) */
	int follow;
	/* for an existing file that has the setting at the old default (or not
	set): the change in words, to ask about it (config_find_new_defaults) */
	const char *change;
	/* the generation of defaults it was asked about in (CONFIG_DEFAULTS_GENERATION;
	0 for 1) */
	int generation;
} config_old_defaults[] =
{
	/* upstream's, which ChupathingyCE kept until v0.5.2b */
	{ "display.menus", "\"pc\"", 0, NULL, 0 },
	/* the Xbox's menus, the default until v0.8.0 (a file that names them
	keeps them) */
#ifndef HALO_BROWSER
	/* (port, this fork: not the browser's, whose default is the PC menus) */
	{ "display.menus", "\"xbox\"", 0,
		"The Chupathingy menus", 0 },
#endif
	/* the Xbox's, until the per-platform defaults of v0.8.0 (a file that
	names them keeps them) */
	{ "display.anti_aliasing", "\"off\"", 0, "Smoother edges (2x multisampling)", 0 },
	{ "display.shadow_resolution", "128", 0, "Sharper shadows (256)", 0 },
	/* asking to join a copied invite, the default until v0.8.0c: a file
	that names "ask" keeps it, one that left it commented out follows
	"never" without a question */
	{ "network.join_from_clipboard", "\"ask\"", 0, NULL, 0 },
	/* the community site's first address, the default until stats.chupathingy.org
	(the same server, so a file that holds it follows without a question) */
	{ "network.browser_url", "\"https://halo.milenko.org\"", 1, NULL, 0 },
#if defined(HALO_ANDROID) && !defined(HALO_BROWSER)
	/* (port, this fork: not the browser's, which keeps 512) */
	{ "audio.buffer_frames", "512", 0, "A larger audio buffer (1024)", 0 },
#endif
#ifndef HALO_CONSOLE_NO_DISCORD
	/* OpenCE's Discord application, which ChupathingyCE kept until v0.7.5c
	(Discord showed "OpenCE" as being played) */
	{ "discord.application_id", "\"1553978809840050229\"", 1, NULL, 0 },
#endif
#ifdef HALO_BROWSER
	/* the browser's internet play, which its page turned off until 2026-10-18
	(its machinery is still off: p2p_native_online): never a player's choice,
	shown again as the default */
	{ "network.online", "false", 1, NULL, 0 },
#endif
	/* a random port each run, until v0.8.1b gave hosting Halo's 2302 (a file
	that names 0 keeps it; the consoles and the server keep 0) */
	{ "network.tunnel_port", "0", 0, "A fixed port for hosting (UDP 2302), to forward on your router", 2 },
	/* a game you host waited for a second player, until it started alone by
	default (a file that names false keeps waiting) */
	{ "game.start_with_one_player", "false", 0, "Start a game you host alone, without waiting for a second player", 3 },
#ifndef HALO_CONSOLE
	/* the stereo pan, the default until Headphone 3D matched the Xbox (a
	file that names "off" keeps it) */
	{ "audio.hrtf", "\"off\"", 0, "Headphone 3D on, as the original Xbox did", 4 },
#endif
#ifndef HALO_CONSOLE
	/* names above every player's head, the default until v0.9.0 played
	multiplayer as the Xbox did (a file that names "all" keeps it, where
	hosts allow it; a console draws none) */
	{ "display.player_names", "\"all\"", 0, "No names above heads, as on the Xbox (a host can allow them)", 5 },
#endif
	/* the follow camera during a long respawn wait, the default until
	v0.9.0 (a file that names "long_waits" keeps it, where hosts allow it) */
	{ "display.follow_camera", "\"long_waits\"", 0, "No follow camera while you wait to respawn, as on the Xbox", 5 },
	/* team changes while the teams stay balanced, the default of the games
	a player hosted until v0.9.0 (a file that names a rule keeps it) */
	{ "network.team_change", "\"balanced\"", 0, "No team changes in games you host, as on the Xbox", 5 },
};

#define NUMBER_OF_CONFIG_OLD_DEFAULTS (sizeof(config_old_defaults) / sizeof(config_old_defaults[0]))

/* the settings an earlier version had under another name, whose value the
player chose goes on under the new one (config_forward_renamed), and the
retired settings a newer one does the job of: an older file that has one
still loads, and the old name's lines are taken out of it */
static const struct
{
	const char *old_name;
	const char *name;
	/* the old setting's default, as written: a value at it was no choice and
	is only taken out (NULL: every value goes on) */
	const char *old_default;
	/* whether the old value goes on even over a value under the new name:
	the old setting turned the new one on too, as debug.solo_game did */
	int combine;
} config_renamed[] =
{
	/* One choice for the launcher and in-game audio settings. */
	{ "audio.resampling", "audio.resampler", NULL, 0 },
	/* the loading screen's one least time, until v0.8.0b: a campaign
	level's now (a multiplayer game's starts at its own default) */
	{ "display.loading_screen_min_seconds", "display.loading_screen_campaign_seconds", NULL, 0 },
	/* Mootjuh's first name for starting a hosted game alone, retired:
	either one being true started it alone (its environment variable,
	HALO_SOLO_GAME, still does: config_environment_aliases) */
	{ "debug.solo_game", "game.start_with_one_player", "false", 1 },
	/* the Guide's names, until v0.9.1, when it was named DELTA (its
	environment variables still work: config_environment_renamed) */
	{ "controls.guide", "controls.delta", NULL, 0 },
	{ "controls.guide_button", "controls.delta_button", NULL, 0 },
	{ "guide.hold_back", "delta.hold_back", NULL, 0 },
	{ "guide.pause_menu", "delta.pause_menu", NULL, 0 },
	{ "guide.notify_in_game", "delta.notify_in_game", NULL, 0 },
	{ "debug.guide_open", "debug.delta_open", NULL, 0 },
	{ "debug.guide_toast", "debug.delta_toast", NULL, 0 },
	{ "debug.guide_section", "debug.delta_section", NULL, 0 },
	{ "debug.guide_row", "debug.delta_row", NULL, 0 },
	{ "debug.guide_test", "debug.delta_test", NULL, 0 },
};

#define NUMBER_OF_CONFIG_RENAMED (sizeof(config_renamed) / sizeof(config_renamed[0]))

#ifndef HALO_XBOX_CONSOLE
/* the environment variables of retired settings (config_renamed) that still
work: one set (not empty, "0", "false", "no" or "off") turns the boolean
setting that took its place on, over the file and its own variable, as the
two settings together did */
static const struct
{
	const char *environment;
	const char *name;
} config_environment_aliases[] =
{
	{ "HALO_SOLO_GAME", "game.start_with_one_player" },
};

#define NUMBER_OF_CONFIG_ENVIRONMENT_ALIASES (sizeof(config_environment_aliases) / sizeof(config_environment_aliases[0]))

/* the environment variables a renamed setting had (config_renamed): read the
same way as its own, when its own is not set */
static const struct
{
	const char *old_environment;
	const char *environment;
} config_environment_renamed[] =
{
	{ "HALO_AUDIO_RESAMPLING", "HALO_AUDIO_RESAMPLER" },
	{ "HALO_KEY_GUIDE", "HALO_KEY_DELTA" },
	{ "HALO_GUIDE_BUTTON", "HALO_DELTA_BUTTON" },
	{ "HALO_GUIDE_HOLD_BACK", "HALO_DELTA_HOLD_BACK" },
	{ "HALO_GUIDE_PAUSE_MENU", "HALO_DELTA_PAUSE_MENU" },
	{ "HALO_GUIDE_NOTIFY_IN_GAME", "HALO_DELTA_NOTIFY_IN_GAME" },
	{ "HALO_GUIDE_OPEN", "HALO_DELTA_OPEN" },
	{ "HALO_GUIDE_TOAST", "HALO_DELTA_TOAST" },
	{ "HALO_GUIDE_SECTION", "HALO_DELTA_SECTION" },
	{ "HALO_GUIDE_ROW", "HALO_DELTA_ROW" },
	{ "HALO_GUIDE_TEST", "HALO_DELTA_TEST" },
};

#define NUMBER_OF_CONFIG_ENVIRONMENT_RENAMED (sizeof(config_environment_renamed) / sizeof(config_environment_renamed[0]))

/* a setting's environment variable, or the one it had before it was renamed */
static const char *config_getenv(const char *environment)
{
	const char *value;
	size_t index;

	if (!environment)
		return NULL;
	value = getenv(environment);
	for (index = 0; !value && index < NUMBER_OF_CONFIG_ENVIRONMENT_RENAMED; index++)
	{
		if (!strcmp(config_environment_renamed[index].environment, environment))
			value = getenv(config_environment_renamed[index].old_environment);
	}
	return value;
}
#endif

/* whether the file's value is the default written as text */
static int config_datum_is(toml_datum_t datum, enum config_type type, const char *text)
{
	struct config_value value = { 0, 0, 0.0, NULL };
	size_t length = strlen(text);

	switch (type)
	{
	case _config_boolean:
		config_set_from_text(&value, type, text);
		return datum.type == TOML_BOOLEAN && !datum.u.boolean == !value.boolean;
	case _config_integer:
		config_set_from_text(&value, type, text);
		return datum.type == TOML_INT64 && datum.u.int64 == value.integer;
	case _config_real:
		config_set_from_text(&value, type, text);
		return (datum.type == TOML_FP64 && datum.u.fp64 == value.real) ||
			(datum.type == TOML_INT64 && (double)datum.u.int64 == value.real);
	case _config_string:
		/* (a TOML basic string without escapes) */
		return datum.type == TOML_STRING && length >= 2 && strlen(datum.u.s) == length - 2 &&
			!strncmp(datum.u.s, text + 1, length - 2);
	}
	return 0;
}

/* a setting's line the player changed but left commented out, "# key =
value" with a value other than the default written there: it does nothing,
which the log says (the file as the game writes it, every line at its
default, says nothing). A setting given a value elsewhere in the file is
left alone */
static void config_report_commented(const char *text, toml_datum_t table)
{
	char section[64] = "";
	const char *line;
	int line_number = 1;

	for (line = text; *line; line_number++)
	{
		const char *end = line + strcspn(line, "\n");
		const char *next = *end ? end + 1 : end;
		size_t index;

		for (index = 0; !config_line_section(line, end, section, sizeof(section)) &&
			index < NUMBER_OF_CONFIG_SETTINGS; index++)
		{
			const struct config_setting *setting = &config_settings[index];
			const char *dot = strchr(setting->name, '.');
			const char *value;
			char *probe;
			size_t probe_size;
			toml_result_t parsed;
			int same;

			if (!(setting->platforms & CONFIG_PLATFORM) || !dot ||
				strncmp(section, setting->name, (size_t)(dot - setting->name)) ||
				section[dot - setting->name] != 0 || !config_line_commented_key(line, end, dot + 1))
			{
				continue;
			}
			if (toml_seek(table, setting->name).type != TOML_UNKNOWN || config_pending[index])
				break;
			/* (the value read as TOML: 1.0 is 1.00) */
			value = (const char *)memchr(line, '=', (size_t)(end - line)) + 1;
			probe_size = (size_t)(end - value) + 8;
			probe = malloc(probe_size);
			if (!probe)
				break;
			snprintf(probe, probe_size, "v = %.*s\n", (int)(end - value), value);
			parsed = toml_parse(probe, (int)strlen(probe));
			same = parsed.ok && config_datum_is(toml_seek(parsed.toptab, "v"), setting->type, setting->default_value);
			toml_free(parsed);
			free(probe);
			if (!same)
			{
				platform_log("config.toml line %d: %s is commented out, so it does nothing; remove the '# ' to use it",
					line_number, setting->name);
			}
			break;
		}
		line = next;
	}
}

/* a file from before config_version (text, parsed as table) wrote every
setting at the default of the version that wrote it, so that a default
changed since never reached it: its lines holding this version's default
are commented out at it, as a new file has them, and config_version
written. Any other value stays, being the player's, even an older
version's default (the player may have chosen it: display.menus = "gearbox"),
which the log says. Returns the new text, or NULL if the file has its
version */
static char *config_update_layout(const char *text, toml_datum_t table)
{
	toml_datum_t version = toml_seek(table, "config_version");
	int lines[NUMBER_OF_CONFIG_SETTINGS];
	struct config_text out = { NULL, 0, 0 };
	int line_number = 1, defaults = 0, version_written;
	const char *line;
	size_t index;

	if (version.type == TOML_INT64 && version.u.int64 >= CONFIG_VERSION)
		return NULL;
	/* (an older version's line is changed where it is) */
	version_written = version.type != TOML_UNKNOWN;
	for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
	{
		const struct config_setting *setting = &config_settings[index];
		toml_datum_t datum = toml_seek(table, setting->name);
		size_t old;

		lines[index] = 0;
		if (datum.type == TOML_UNKNOWN)
			continue;
		if (config_datum_is(datum, setting->type, setting->default_value))
		{
			lines[index] = datum.lineno;
			continue;
		}
		for (old = 0; old < NUMBER_OF_CONFIG_OLD_DEFAULTS; old++)
		{
			if (!strcmp(config_old_defaults[old].name, setting->name) &&
				config_datum_is(datum, setting->type, config_old_defaults[old].default_value))
			{
				platform_log("settings: %s = %s is kept (an older version's default; this version's is %s, which "
					"commenting the line out follows)", setting->name,
					config_old_defaults[old].default_value, setting->default_value);
			}
		}
	}
	for (line = text; *line; line_number++)
	{
		const char *end = line + strcspn(line, "\n");
		const char *next = *end ? end + 1 : end;
		char section[64];
		long setting_index = -1;

		for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
		{
			/* (only the line "key = value" in the section: not a dotted key
			or an inline table, which hold more) */
			if (lines[index] == line_number &&
				config_line_key(line, end, strchr(config_settings[index].name, '.') + 1))
			{
				setting_index = (long)index;
			}
		}
		if (version.type != TOML_UNKNOWN && version.lineno == line_number &&
			config_line_key(line, end, "config_version"))
		{
			config_append(&out, CONFIG_VERSION_LINE);
		}
		else if (setting_index >= 0)
		{
			const struct config_setting *setting = &config_settings[setting_index];
			char buffer[256];

			snprintf(buffer, sizeof(buffer), "# %s = %s\n", strchr(setting->name, '.') + 1, setting->default_value);
			config_append(&out, buffer);
			defaults++;
		}
		else
		{
			char *copy;

			/* (the version goes before the first section, as TOML has it,
			after the blank line that is there) */
			if (!version_written && config_line_section(line, end, section, sizeof(section)))
			{
				config_append(&out, CONFIG_VERSION_LINES "\n");
				version_written = 1;
			}
			copy = config_copy(line, (size_t)(next - line));
			if (copy)
				config_append(&out, copy);
			free(copy);
		}
		line = next;
	}
	if (!version_written)
	{
		if (out.length && out.buffer[out.length - 1] != '\n')
			config_append(&out, "\n");
		config_append(&out, CONFIG_VERSION_TEXT);
	}
	platform_log("settings: config.toml updated (config_version %d): %d lines at this version's default commented "
		"out, to follow it; every other value is kept", CONFIG_VERSION, defaults);
	return out.buffer;
}

/* whether the value is the setting's default, or one an earlier version had */
static int config_datum_is_a_default(toml_datum_t datum, const struct config_setting *setting)
{
	size_t old;

	if (config_datum_is(datum, setting->type, setting->default_value))
		return 1;
	for (old = 0; old < NUMBER_OF_CONFIG_OLD_DEFAULTS; old++)
	{
		if (!strcmp(config_old_defaults[old].name, setting->name) &&
			config_datum_is(datum, setting->type, config_old_defaults[old].default_value))
		{
			return 1;
		}
	}
	return 0;
}

/* whether text has the setting commented out at a default in its section,
"# key = ..." */
static int config_text_has_commented_key(const char *text, const char *name)
{
	const char *dot = strchr(name, '.');
	char section[64], current[64] = "";
	const char *line;

	snprintf(section, sizeof(section), "%.*s", (int)(dot - name), name);
	for (line = text; *line;)
	{
		const char *end = line + strcspn(line, "\n");

		if (!config_line_section(line, end, current, sizeof(current)) && !strcmp(current, section) &&
			config_line_commented_key(line, end, dot + 1))
		{
			return 1;
		}
		line = *end ? end + 1 : end;
	}
	return 0;
}

/* whether the line (from its '#') is a setting commented out, "# key = ..." */
static int config_line_is_commented_setting(const char *line)
{
	const char *start;

	line++;
	while (*line == ' ' || *line == '\t')
		line++;
	start = line;
	while ((*line >= 'a' && *line <= 'z') || (*line >= '0' && *line <= '9') || *line == '_')
		line++;
	if (line == start)
		return 0;
	while (*line == ' ' || *line == '\t')
		line++;
	return *line == '=';
}

/* a version from before config_version, run on a file of this layout, sees
the settings commented out at their default as missing, and adds each as a
value at its own default (with its comment, after a blank line) at the end
of its section: the file then holds the setting twice, "# key = default"
from this layout and "key = value" from the older version, and the value
pins the older version's default. Such a value that is a default, this
version's or an older one, is taken out with its comment, so that the
setting follows this version's default again; a value that is no default
stays, being the player's. With asked, only the settings asked about (and
values at this version's default): one at an older default that the player
kept in an earlier question stays. Returns the new text, or NULL if there
was none */
static char *config_drop_added_defaults(const char *text, toml_datum_t table, const int *asked)
{
	toml_datum_t version = toml_seek(table, "config_version");
	int lines[NUMBER_OF_CONFIG_SETTINGS];
	struct config_text out = { NULL, 0, 0 };
	int line_number = 1, dropped = 0, any = 0;
	const char *line;
	size_t index;

	if (version.type != TOML_INT64 || version.u.int64 < 2)
		return NULL;
	for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
	{
		const struct config_setting *setting = &config_settings[index];
		toml_datum_t datum = toml_seek(table, setting->name);

		lines[index] = 0;
		if (datum.type != TOML_UNKNOWN && config_datum_is_a_default(datum, setting) &&
			(!asked || asked[index] || config_datum_is(datum, setting->type, setting->default_value)) &&
			config_text_has_commented_key(text, setting->name))
		{
			lines[index] = datum.lineno;
			any = 1;
		}
	}
	if (!any)
		return NULL;
	for (line = text; *line; line_number++)
	{
		const char *end = line + strcspn(line, "\n");
		const char *next = *end ? end + 1 : end;
		int drop = 0;

		for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS && !drop; index++)
		{
			drop = lines[index] == line_number &&
				config_line_key(line, end, strchr(config_settings[index].name, '.') + 1);
		}
		if (drop)
		{
			/* (its comment above it, and the blank line before that) */
			while (out.length)
			{
				size_t start = out.length - 1;
				const char *first;

				while (start > 0 && out.buffer[start - 1] != '\n')
					start--;
				for (first = out.buffer + start; *first == ' ' || *first == '\t'; first++)
				{
				}
				/* (not another setting's line, "# key = value") */
				if (*first != '#' || config_line_is_commented_setting(first))
					break;
				out.length = start;
				out.buffer[start] = 0;
			}
			if (out.length >= 2 && out.buffer[out.length - 1] == '\n' && out.buffer[out.length - 2] == '\n')
				out.buffer[--out.length] = 0;
			dropped++;
		}
		else
		{
			char *copy = config_copy(line, (size_t)(next - line));

			if (copy)
				config_append(&out, copy);
			free(copy);
		}
		line = next;
	}
	platform_log("settings: config.toml held %d settings twice, commented out and as a default an older version "
		"added; those values are taken out, to follow this version's defaults", dropped);
	return out.buffer;
}

/* a default's text without its quotes, as config_write takes it */
static void config_unquote(const char *text, char *out, size_t size)
{
	size_t length = strlen(text);

	if (length >= 2 && text[0] == '"')
	{
		text++;
		length -= 2;
	}
	if (length >= size)
		length = size - 1;
	memcpy(out, text, length);
	out[length] = 0;
}

#ifndef HALO_SERVER
/* whether the setting is commented out in text ("# key = ...") at the value
(a default as written): 1 if so, 0 if at another, -1 if it is not there */
static int config_commented_value_is(const char *text, const struct config_setting *setting, const char *value_text)
{
	const char *dot = strchr(setting->name, '.');
	char section[64], current[64] = "";
	const char *line;

	snprintf(section, sizeof(section), "%.*s", (int)(dot - setting->name), setting->name);
	for (line = text; *line;)
	{
		const char *end = line + strcspn(line, "\n");

		if (!config_line_section(line, end, current, sizeof(current)) && !strcmp(current, section) &&
			config_line_commented_key(line, end, dot + 1))
		{
			const char *value = (const char *)memchr(line, '=', (size_t)(end - line)) + 1;
			size_t probe_size = (size_t)(end - value) + 8;
			char *probe = malloc(probe_size);
			toml_result_t parsed;
			int same;

			if (!probe)
				return 0;
			snprintf(probe, probe_size, "v = %.*s\n", (int)(end - value), value);
			parsed = toml_parse(probe, (int)strlen(probe));
			same = parsed.ok && config_datum_is(toml_seek(parsed.toptab, "v"), setting->type, value_text);
			toml_free(parsed);
			free(probe);
			return same;
		}
		line = *end ? end + 1 : end;
	}
	return -1;
}

#endif

/* An existing file (text, parsed as table) whose settings this version's
defaults would change: those at an older default that follow the default (at
the old one, commented out, or not there at all, the file being from before
the setting), and those an older version wrote as a value beside the
commented one (config_drop_added_defaults). They are listed in
config_pending, to be asked about once (config_new_defaults_pending); the
file is left as it is, and the settings keep their old values, until the
player answers. A file that was answered (game.defaults_answered) has none.
The dedicated server keeps its own defaults and is never asked. */
static void config_find_new_defaults(const char *text, toml_datum_t table)
{
#ifndef HALO_SERVER
	toml_datum_t version = toml_seek(table, "config_version");
	toml_datum_t answered = toml_seek(table, "game.defaults_answered");
	size_t old;

	long answered_generation = answered.type == TOML_INT64 ? (long)answered.u.int64 : 0;

	if (answered_generation >= CONFIG_DEFAULTS_GENERATION)
		return;
	for (old = 0; old < NUMBER_OF_CONFIG_OLD_DEFAULTS; old++)
	{
		long index = config_old_defaults[old].change ? config_setting_index(config_old_defaults[old].name) : -1;
		int generation = config_old_defaults[old].generation ? config_old_defaults[old].generation : 1;
		const struct config_setting *setting;
		toml_datum_t datum;

		/* (asked about already, in an earlier generation's question) */
		if (index < 0 || generation <= answered_generation)
			continue;
		setting = &config_settings[index];
		if (!(setting->platforms & CONFIG_PLATFORM) || !strcmp(config_old_defaults[old].default_value, setting->default_value))
			continue;
		datum = toml_seek(table, setting->name);
		if (datum.type != TOML_UNKNOWN)
		{
			if (version.type == TOML_INT64 && version.u.int64 >= 2 &&
				config_datum_is(datum, setting->type, config_old_defaults[old].default_value) &&
				config_text_has_commented_key(text, setting->name))
			{
				config_pending[index] = 2;
			}
		}
		else
		{
			int commented = config_commented_value_is(text, setting, config_old_defaults[old].default_value);

			/* A missing menu setting should open Forerunner's shell. An
			 * actual older config comment still participates in migration. */
			if (commented == 0 || (commented < 0 && !strcmp(setting->name, "display.menus")))
				continue;
#ifdef HALO_XBOX_CONSOLE
			/* port: the original Xbox has no screen to ask on, so its
			question never came and a file it wrote before a default changed
			kept the old one for good (an Xbox that ran an earlier build kept
			waiting for a second player: warthog-xbox#106). A setting left
			commented out there was never a choice, so it follows the new
			default; one the file names keeps its value */
			continue;
#else
			config_pending[index] = 1;
#endif
		}
		if (config_pending[index])
			config_pending_old[index] = config_old_defaults[old].default_value;
	}
#else
	(void)text;
	(void)table;
#endif
}

/* whether the line is blank */
static int config_line_blank(const char *line, const char *end)
{
	while (line < end && (*line == ' ' || *line == '\t' || *line == '\r'))
		line++;
	return line == end;
}

/* whether the line is a comment */
static int config_line_comment(const char *line, const char *end)
{
	while (line < end && (*line == ' ' || *line == '\t'))
		line++;
	return line < end && *line == '#';
}

/* a file that holds, for a setting whose old default is followed, that
default as a value: the setting's lines are taken out of it (the value, and
a copy commented out at that default with its help text of that day, each
with the comment above it and one blank line), and config_add_missing then
writes it again as this version has it, commented out at the current
default, so that it follows. Returns the new text, or NULL if there was
nothing to change */
static char *config_follow_old_defaults(const char *text, toml_datum_t table)
{
	char *result = NULL;
	size_t old;

	for (old = 0; old < NUMBER_OF_CONFIG_OLD_DEFAULTS; old++)
	{
		const char *source = result ? result : text;
		const struct config_setting *setting;
		struct config_text out = { NULL, 0, 0 };
		toml_datum_t datum;
		const char *dot, *line;
		const char **starts;
		size_t count = 0, capacity = 0, line_index, found = 0;
		unsigned char *drop;
		char section[64], current[64] = "";
		long index = config_old_defaults[old].follow ? config_setting_index(config_old_defaults[old].name) : -1;

		if (index < 0)
			continue;
		setting = &config_settings[index];
		datum = toml_seek(table, setting->name);
		if (!config_datum_is(datum, setting->type, config_old_defaults[old].default_value) ||
			config_datum_is(datum, setting->type, setting->default_value))
			continue;
		dot = strchr(setting->name, '.');
		snprintf(section, sizeof(section), "%.*s", (int)(dot - setting->name), setting->name);
		for (line = source; *line; line += strcspn(line, "\n") + (line[strcspn(line, "\n")] ? 1 : 0))
			capacity++;
		starts = malloc((capacity + 1) * sizeof(*starts));
		drop = calloc(capacity + 1, 1);
		if (!starts || !drop)
		{
			free(starts);
			free(drop);
			continue;
		}
		for (line = source; *line; line += strcspn(line, "\n") + (line[strcspn(line, "\n")] ? 1 : 0))
			starts[count++] = line;
		starts[count] = line;
		for (line_index = 0; line_index < count; line_index++)
		{
			const char *start = starts[line_index];
			const char *end = start + strcspn(start, "\n");

			if (config_line_section(start, end, current, sizeof(current)))
				continue;
			if (!strcmp(current, section) &&
				(config_line_key(start, end, dot + 1) || config_line_commented_key(start, end, dot + 1)))
			{
				size_t back = line_index;

				drop[line_index] = 1;
				found++;
				while (back > 0 && config_line_comment(starts[back - 1], starts[back - 1] + strcspn(starts[back - 1], "\n")))
					drop[--back] = 1;
				if (back > 0 && config_line_blank(starts[back - 1], starts[back - 1] + strcspn(starts[back - 1], "\n")))
					drop[back - 1] = 1;
			}
		}
		if (found)
		{
			for (line_index = 0; line_index < count; line_index++)
			{
				if (!drop[line_index])
				{
					char *copy = config_copy(starts[line_index], (size_t)(starts[line_index + 1] - starts[line_index]));

					if (copy)
						config_append(&out, copy);
					free(copy);
				}
			}
			if (out.buffer)
			{
				free(result);
				result = out.buffer;
				platform_log("settings: %s = %s was an older version's default; it follows this version's (%s) now",
					setting->name, config_old_defaults[old].default_value, setting->default_value);
			}
		}
		free(starts);
		free(drop);
	}
	return result;
}

/* text with the setting's line (line_text, "key = value\n") in its section:
in place of its value, or of its line commented out at the default when it
has no value (the help text above it kept), or else at the end of its
section, or in a new section at the end. Returns the new text, or NULL */
static char *config_text_with_line(const char *text, const char *name, const char *line_text)
{
	const char *dot = strchr(name, '.');
	char wanted[80], key[64], current[64] = "";
	struct config_text out = { 0 };
	const char *line;
	int written = 0, in_section = 0, has_value;

	if (!dot)
		return NULL;
	snprintf(wanted, sizeof(wanted), "%.*s", (int)(dot - name), name);
	snprintf(key, sizeof(key), "%s", dot + 1);
	/* (the commented-out line is the one replaced only when there is no
	value) */
	has_value = config_text_has_key(text, name, 0);
	for (line = text; *line;)
	{
		const char *end = line + strcspn(line, "\n");
		const char *next = *end ? end + 1 : end;

		if (config_line_section(line, end, current, sizeof(current)))
		{
			/* (leaving the section without the key: it goes at its end) */
			if (in_section && !written)
			{
				config_append(&out, line_text);
				written = 1;
			}
			in_section = !strcmp(current, wanted);
		}
		else if (in_section && !written &&
			(has_value ? config_line_key(line, end, key) : config_line_commented_key(line, end, key)))
		{
			config_append(&out, line_text);
			written = 1;
			line = next;
			continue;
		}
		{
			char *copy = config_copy(line, (size_t)(next - line));

			if (copy)
			{
				config_append(&out, copy);
				free(copy);
			}
		}
		line = next;
	}
	if (!written)
	{
		if (out.length && out.buffer[out.length - 1] != '\n')
			config_append(&out, "\n");
		if (!in_section)
		{
			/* (appended in pieces: a section name of any length fits) */
			config_append(&out, "\n[");
			config_append(&out, wanted);
			config_append(&out, "]\n");
		}
		config_append(&out, line_text);
	}
	return out.buffer;
}

/* text with a renamed setting's value (as written) in its section, as
config_add_missing adds a setting: after the section's last line that is
not blank, with its help text, the value in place of its commented-out
default. Returns the new text, or NULL when the file has no such section */
static char *config_text_with_setting(const char *text, const struct config_setting *setting, const char *value)
{
	const char *dot = strchr(setting->name, '.');
	const char *line, *insert = NULL;
	char header[72], buffer[320];
	struct config_text block = { NULL, 0, 0 };
	struct config_text updated = { NULL, 0, 0 };
	size_t last;

	snprintf(header, sizeof(header), "[%.*s]", (int)(dot - setting->name), setting->name);
	for (line = text; *line;)
	{
		const char *start = line;
		size_t length = strcspn(line, "\n");

		while (*start == ' ' || *start == '\t')
			start++;
		if (insert && (*start == '[' || !strncmp(start, CONFIG_ADVANCED_MARK, strlen(CONFIG_ADVANCED_MARK))))
			break;
		if (!insert && !strncmp(start, header, strlen(header)))
			insert = line + length;
		else if (insert && start < line + length && *start != '\r')
			insert = line + length;
		line += length;
		if (*line)
			line++;
	}
	if (!insert)
		return NULL;
	if (*insert)
		insert++;
	config_append_setting(&block, setting);
	if (!block.buffer)
		return NULL;
	/* (the commented-out default, its last line, becomes the value) */
	for (last = block.length - 1; last > 0 && block.buffer[last - 1] != '\n'; last--)
		;
	block.buffer[last] = 0;
	block.length = last;
	snprintf(buffer, sizeof(buffer), "%s = %s\n", dot + 1, value);
	config_append(&block, buffer);
	{
		char *before = config_copy(text, (size_t)(insert - text));

		if (before)
			config_append(&updated, before);
		free(before);
	}
	if (insert > text && insert[-1] != '\n')
		config_append(&updated, "\n");
	config_append(&updated, block.buffer);
	config_append(&updated, insert);
	free(block.buffer);
	return updated.buffer;
}

/* the sections an older version wrote whose settings all moved to another
(config_renamed): the Guide's [guide], until v0.9.1, now [delta] */
static const char *const config_retired_sections[] = { "guide" };

/* a file with a retired section left empty (comments and blank lines only,
once config_forward_renamed took its settings out): its header and note
are taken out, with the blank line before them. A section with a line of
any other kind stays. Returns the new text, or NULL if there was nothing to
change */
static char *config_drop_retired_sections(const char *text)
{
	char *result = NULL;
	size_t retired;

	for (retired = 0; retired < sizeof(config_retired_sections) / sizeof(config_retired_sections[0]); retired++)
	{
		const char *source = result ? result : text;
		const char *line, *header = NULL, *after = NULL, *start;
		char current[64];
		int in_section = 0, empty = 1;
		struct config_text out = { NULL, 0, 0 };

		for (line = source; *line && !after;)
		{
			const char *end = line + strcspn(line, "\n");
			const char *next = *end ? end + 1 : end;

			if (config_line_section(line, end, current, sizeof(current)))
			{
				if (in_section)
					after = line;
				else if (!strcmp(current, config_retired_sections[retired]))
				{
					header = line;
					in_section = 1;
				}
			}
			else if (in_section && !config_line_blank(line, end) && !config_line_comment(line, end))
				empty = 0;
			line = next;
		}
		if (!header || !empty)
			continue;
		if (!after)
			after = source + strlen(source);
		/* (the blank line before the header stays, before the next one) */
		start = header;
		{
			char *before = config_copy(source, (size_t)(start - source));

			if (before)
				config_append(&out, before);
			free(before);
		}
		config_append(&out, after);
		if (!out.buffer)
			continue;
		free(result);
		result = out.buffer;
		platform_log("settings: [%s] (an older version's) taken out of config.toml", config_retired_sections[retired]);
	}
	return result;
}

/* a file that holds a setting under its older name (config_renamed): that
name's lines are taken out of it (its value, and its line commented out at
the default with its help text of that day, each with the comment above it
and one blank line), and a value the player chose there goes in under the
new name where the old one was, with the new setting's help text, as
config_write writes a choice; a value already given under the new name is
the one kept (unless the old one combines with it). A new name in another
section, or one that has a value, takes the value on its own line, as
config_write has it. A value at the old setting's default, and a setting
not chosen (only commented out), are only taken out: config_add_missing
writes the new one at its default. Returns the new text, or NULL if there
was nothing to change */
static char *config_forward_renamed(const char *text, toml_datum_t table)
{
	char *result = NULL;
	size_t renamed;

	for (renamed = 0; renamed < NUMBER_OF_CONFIG_RENAMED; renamed++)
	{
		const char *source = result ? result : text;
		const char *old_name = config_renamed[renamed].old_name;
		const char *old_dot = strchr(old_name, '.');
		long index = config_setting_index(config_renamed[renamed].name);
		const struct config_setting *setting;
		struct config_text out = { NULL, 0, 0 };
		struct config_text block = { NULL, 0, 0 };
		const char *line;
		const char **starts;
		unsigned char *drop;
		size_t count = 0, capacity = 0, line_index, value_line = (size_t)-1, found = 0;
		char section[64], current[64] = "", value[256] = "";
		int forward, given, in_place;
		toml_datum_t old_datum = toml_seek(table, old_name);

		if (index < 0 || !old_dot)
			continue;
		setting = &config_settings[index];
		given = toml_seek(table, setting->name).type != TOML_UNKNOWN;
		forward = old_datum.type != TOML_UNKNOWN && (!given || config_renamed[renamed].combine) &&
			(!config_renamed[renamed].old_default ||
			!config_datum_is(old_datum, setting->type, config_renamed[renamed].old_default));
		snprintf(section, sizeof(section), "%.*s", (int)(old_dot - old_name), old_name);
		/* (the new name's lines where the old one's were: only in the same
		section, and with no value of its own there) */
		in_place = !given && !strncmp(setting->name, old_name, (size_t)(old_dot - old_name) + 1);
		for (line = source; *line; line += strcspn(line, "\n") + (line[strcspn(line, "\n")] ? 1 : 0))
			capacity++;
		starts = malloc((capacity + 1) * sizeof(*starts));
		drop = calloc(capacity + 1, 1);
		if (!starts || !drop)
		{
			free(starts);
			free(drop);
			continue;
		}
		for (line = source; *line; line += strcspn(line, "\n") + (line[strcspn(line, "\n")] ? 1 : 0))
			starts[count++] = line;
		starts[count] = line;
		for (line_index = 0; line_index < count; line_index++)
		{
			const char *start = starts[line_index];
			const char *end = start + strcspn(start, "\n");
			int is_value;

			if (config_line_section(start, end, current, sizeof(current)))
				continue;
			is_value = config_line_key(start, end, old_dot + 1);
			if (strcmp(current, section) || (!is_value && !config_line_commented_key(start, end, old_dot + 1)))
				continue;
			{
				size_t back = line_index;

				drop[line_index] = 1;
				found++;
				while (back > 0 && config_line_comment(starts[back - 1], starts[back - 1] + strcspn(starts[back - 1], "\n")))
					drop[--back] = 1;
				if (back > 0 && config_line_blank(starts[back - 1], starts[back - 1] + strcspn(starts[back - 1], "\n")))
					drop[back - 1] = 1;
			}
			/* (the value as the player wrote it) */
			if (is_value && value_line == (size_t)-1)
			{
				const char *text_start = (const char *)memchr(start, '=', (size_t)(end - start)) + 1;
				const char *text_end = end;

				while (text_start < text_end && (*text_start == ' ' || *text_start == '\t'))
					text_start++;
				while (text_end > text_start && (text_end[-1] == ' ' || text_end[-1] == '\t' || text_end[-1] == '\r'))
					text_end--;
				if ((size_t)(text_end - text_start) < sizeof(value))
				{
					memcpy(value, text_start, (size_t)(text_end - text_start));
					value[text_end - text_start] = 0;
					value_line = line_index;
				}
			}
		}
		if (forward && value_line != (size_t)-1 && in_place)
		{
			char buffer[320];
			size_t last;

			/* the new setting's lines, its key taken out of its comment */
			config_append_setting(&block, setting);
			if (block.buffer)
			{
				for (last = block.length - 1; last > 0 && block.buffer[last - 1] != '\n'; last--)
					;
				block.buffer[last] = 0;
				block.length = last;
				snprintf(buffer, sizeof(buffer), "%s = %s\n", strchr(setting->name, '.') + 1, value);
				config_append(&block, buffer);
			}
		}
		if (found)
		{
			for (line_index = 0; line_index < count; line_index++)
			{
				if (line_index == value_line && block.buffer)
					config_append(&out, block.buffer);
				if (!drop[line_index])
				{
					char *copy = config_copy(starts[line_index], (size_t)(starts[line_index + 1] - starts[line_index]));

					if (copy)
						config_append(&out, copy);
					free(copy);
				}
			}
			if (out.buffer && forward && value_line != (size_t)-1 && !in_place)
			{
				char line_text[320];
				char *moved;

				snprintf(line_text, sizeof(line_text), "%s = %s\n", strchr(setting->name, '.') + 1, value);
				/* (a section without the setting's line: its whole block) */
				moved = config_text_has_key(out.buffer, setting->name, 1) ? NULL :
					config_text_with_setting(out.buffer, setting, value);
				if (!moved)
					moved = config_text_with_line(out.buffer, setting->name, line_text);
				if (moved)
				{
					free(out.buffer);
					out.buffer = moved;
				}
			}
			if (out.buffer)
			{
				free(result);
				result = out.buffer;
				if (forward && value_line != (size_t)-1)
					platform_log("settings: %s = %s goes on as %s", old_name, value, setting->name);
				else
					platform_log("settings: %s (an older version's) taken out of config.toml", old_name);
			}
		}
		free(block.buffer);
		free(starts);
		free(drop);
	}
	{
		char *dropped = config_drop_retired_sections(result ? result : text);

		if (dropped)
		{
			free(result);
			result = dropped;
		}
	}
	return result;
}

/* ---------- words */

/* the settings that take one of a few words: one in any case is taken (as
written here), and another is said once in the log */
static const struct
{
	const char *name;
	/* NULL ended; "" where empty is one (display.shield_color's are 19) */
	const char *words[24];
	/* what the game does with another, for the log (NULL: what reads the
	setting says it) */
	const char *otherwise;
} config_words[] =
{
	{ "vr.height", { "standing", "real_size", "seated", NULL }, "\"standing\"" },
#ifdef HALO_PORT_GYRO_SDL
	{ "input.gyro_aim", { "false", "true", "zoom", NULL }, "\"false\"" },
	{ "input.gyro_horizontal_axis", { "yaw", "roll", NULL }, "\"yaw\"" },
#endif
	{ "display.theme", { "blue", "red", "green", "orange", "live", NULL }, "\"blue\"" },
	{ "delta.guide_background", { "auto", "plain", "cellwall", NULL }, "\"auto\"" },
	{ "display.mode", { "", "fullscreen", "borderless", "windowed", NULL }, "display.fullscreen's" },
	{ "delta.confirm_button", { "bottom", "right", NULL }, "\"bottom\"" },
	{ "tuning.effects", { "full", "reduced", "minimal", NULL }, NULL },
	{ "display.resolution_scaling", { "native", "75%", "50%", "25%", "original", NULL }, RESOLUTION_SCALING },
	{ "tuning.present_mode", { "vblank", "adaptive", NULL }, NULL },
	{ "display.vrr", { "off", "on", "auto", NULL }, "\"off\"" },
	{ "display.anti_aliasing", { "off", "fxaa", "smaa", "ssaa2x", "msaa2x", "msaa4x", "msaa8x", NULL }, NULL },
	{ "display.menus", { "xbox", "gearbox", "pc", "chupathingy", NULL }, NULL },
	{ "display.menus_engine", { "widgets", "overlay", NULL }, DEFAULT_MENUS_ENGINE },
	{ "display.console_style", { "dropdown", "classic", NULL }, "\"dropdown\"" },
	{ "display.title_font", { "classic", "cyborg", "halo", NULL }, "\"classic\"" },
	{ "display.player_names", { "all", "allies", "allys", "enemies", "none", NULL }, "\"none\"" },
	{ "display.death_camera", { "xbox", "body", "coop_eyes", NULL }, "\"xbox\"" },
	{ "display.auto_scoreboard", { "off", "dead", "always", NULL }, "\"off\"" },
	{ "display.scoreboard_team_layout", { "teams", "score", NULL }, "\"teams\"" },
	{ "display.scoreboard_platforms", { "auto", "on", "off", NULL }, "\"auto\"" },
	{ "display.follow_camera", { "long_waits", "always", "off", NULL }, "\"off\"" },
	{ "display.match_timer", { "off", "remaining", "elapsed", NULL }, "\"off\"" },
	{ "display.match_timer_position", { "top", "bottom_right", NULL }, "\"top\"" },
	{ "display.online_games_view", { "all", "public", "chupathingy", "opence",
#ifdef _WIN64
		"pinned",
#endif
		NULL }, "\"public\"" },
	{ "display.opence_empty_servers", { "folded", "shown", NULL }, "\"folded\"" },
	{ "display.texture_decode", { "auto", "gpu", "cpu", NULL }, "\"auto\"" },
	{ "input.touch_controls", { "on", "auto", "off", NULL }, "\"on\"" },
	{ "game.console_log", { "important", "all", "none", NULL }, "\"important\"" },
	{ "game.move_old_map_folders", { "ask", "yes", "no", NULL }, "\"ask\"" },
	{ "network.service", { "delta", "ogh_live", NULL }, "\"delta\"" },
	{ "network.protocol", { "auto", "opence", "delta", NULL }, NULL },
	{ "network.map_downloads", { "ask", "always", "never", NULL }, "\"ask\"" },
	{ "network.fair_play", { "refuse", "log", "off", NULL }, "\"refuse\"" },
	{ "network.workshop_downloads", { "ask", "always", "never", NULL }, "\"ask\"" },
#ifdef HALO_HOST_MAP_DOWNLOADS
	{ "network.map_downloads_from_host", { "off", "ask", "always", NULL }, "\"off\"" },
#endif
	{ "network.playlist_downloads", { "ask", "always", "never", NULL }, "\"ask\"" },
	{ "network.join_from_clipboard", { "ask", "always", "never", NULL }, "\"never\"" },
	{ "network.team_change", { "off", "balanced", "allow", NULL }, "\"off\"" },
#ifndef HALO_CONSOLE_NO_DISCORD
	{ "discord.presence", { "full", "minimal", "off", NULL }, "\"full\"" },
#endif
	{ "network.platform_limits", { "on", "off", NULL }, "\"on\"" },
	{ "console.delta", { "auto", "on", "off", NULL }, "\"auto\"" },
	{ "network.coop_friendly_fire", { "off", "on", "shields_only", "explosives_only", NULL }, NULL },
	{ "network.shield_effects", { "stock", "glow", "light_show", "overshield", "glow_overshield",
		"light_show_overshield", "players", NULL }, NULL },
	{ "campaign.bigger_battles", { "off", "2x", "3x", NULL }, "\"off\"" },
	{ "network.coop_enemies_mode", { "none", "per_player", "multiplier", NULL }, "\"none\"" },
	{ "crash_reports.upload", { "ask", "yes", "no", NULL }, "\"ask\"" },
	{ "display.hud_button_style", { "classic", "gems", "menu_gems", "dark_gems", "xbox_modern",
		"ps_classic", "ps_gems", "ps_dark_gems", "ps_modern", "switch_classic", "switch_gems", "switch_modern", "keyboard", NULL }, NULL },
	{ "input.button_style", { "auto", "duke", "xbox", "playstation", "switch", "xbox_360", "xbox_slim", NULL },
		"\"auto\"" },
	{ "input.button_look", { "gem", "flat", "dark_gems", NULL }, "\"gem\"" },
	{ "display.hud_button_style_xbox", { "classic", "gems", "menu_gems", "dark_gems", "xbox_modern", NULL }, NULL },
	{ "display.hud_bumper_style", { "original", "modern", NULL }, NULL },
	{ "display.hud_button_style_ps", { "ps_classic", "ps_gems", "ps_dark_gems", "ps_modern", NULL }, NULL },
	{ "display.hud_button_style_switch", { "switch_classic", "switch_gems", "switch_modern", NULL }, NULL },
	{ "server.vpn_policy", { "link", "block", "off", NULL }, NULL },
	{ "server.vpn_fail", { "open", "closed", NULL }, NULL },
	{ "network.votekick_threshold", { "dynamic", "static", NULL }, NULL },
	{ "server.coop_bsp_switch", { "majority", "anyone", NULL }, NULL },
	{ "network.link_share", { "when_needed", "always", "never", NULL }, NULL },
	{ "network.coop_team_wipe", { "auto", "revert", "respawn", "regroup", NULL }, NULL },
	{ "display.chat_style", { "colors", "white", NULL }, NULL },
	{ "display.shield_glow_intensity", { "default", "light_show", NULL }, NULL },
	{ "display.armor_finish", { "classic", "scout", "recon", "commando", NULL }, "classic" },
	{ "display.armor_helmet", { "classic", "scout", "recon", "commando", NULL }, "classic" },
	{ "display.armor_shoulders", { "classic", "scout", "recon", "commando", NULL }, "classic" },
	{ "display.armor_chest", { "classic", "scout", "recon", "commando", NULL }, "classic" },
	{ "display.shield_look", { "classic", "classic_with_sprinkles", NULL }, NULL },
	{ "display.infection_forms", { "classic", "human", "elite", NULL }, "classic" },
	{ "display.shield_color", { "default", "white", "black", "red", "blue", "gray", "yellow", "green", "pink",
		"purple", "cyan", "cobalt", "orange", "teal", "sage", "brown", "tan", "maroon", "salmon", NULL }, NULL },
	{ "audio.resampler", { "xbox", "sinc", "linear", NULL }, NULL },
	{ "audio.voice_chat", { "push_to_talk", "open_mic", "off", NULL }, NULL },
	{ "game.language", { "", "ja", "de", "fr", "es", "it", NULL }, NULL },
	{ "network.text_chat", { "on", "links", "off", NULL }, NULL },
	{ "server.chat_filter", { "off", "censor", "block", NULL }, NULL },
	{ "server.chat_filter_slurs", { "off", "severe", "strong", "mild", NULL }, NULL },
	{ "server.chat_filter_swearing", { "off", "severe", "strong", "mild", NULL }, NULL },
	{ "server.chat_filter_insults", { "off", "severe", "strong", "mild", NULL }, NULL },
#ifndef HALO_PORT_VOICE
	{ "network.voice_mode", { "off", "team_proximity", "team_enemy_proximity", "team_global",
		"team_global_enemy_proximity", NULL }, NULL },
#endif
	{ "streamer.slurs", { "off", "severe", "strong", "mild", NULL }, NULL },
	{ "streamer.swearing", { "off", "severe", "strong", "mild", NULL }, NULL },
	{ "streamer.insults", { "off", "severe", "strong", "mild", NULL }, NULL },
#ifdef _WIN64
	{ "launcher.ark_renderer", { "ark_default", "vulkan", "d3d11", "d3d12", "gl", "bgfx-gl", NULL }, "\"ark_default\"" },
	{ "launcher.ark_local_difficulty", { "easy", "normal", "heroic", "legendary", NULL }, "\"normal\"" },
	{ "launcher.ark_campaign_players", { "1", "2", "3", "4", NULL }, "\"1\"" },
	{ "launcher.odst_firefight_lives", { "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", NULL }, "\"7\"" },
	{ "launcher.halo3_picture", { "classic", "native", "super", NULL }, "\"classic\"" },
	{ "launcher.halo3_bloom", { "original", "half", "off", NULL }, "\"original\"" },
	{ "launcher.halo3_exposure", { "auto", "level", NULL }, "\"auto\"" },
	{ "launcher.halo2_shadows", { "ark_default", "full", "cheap", "off", NULL }, "\"ark_default\"" },
	{ "launcher.halo2_materials", { "ark_default", "full", "cheap", NULL }, "\"ark_default\"" },
#endif
#ifdef HALO_HALO2
	{ "halo2.gameplay", { "xbox", "disc", NULL }, "\"xbox\"" },
	{ "halo2.menus", { "xbox", "mcc", NULL }, "\"xbox\"" },
	{ "halo3.menus", { "xbox360", "mcc", NULL }, "\"xbox360\"" },
	{ "halo3.front_end", { "auto", "chupathingy", "basic", NULL }, "\"auto\"" },
	{ "halo3.menu_background", { "level", "live", "still", "plain", NULL }, "\"level\"" },
#endif
#if defined(HALO_HALO2)
	{ "halo2.materials", { "full", "cheap", NULL }, "\"full\"" },
	{ "halo2.shadows", { "", "full", "cheap", "stencil", "off", "auto", NULL }, "each build's own" },
	{ "halo2.physics", { "", "full", "reduced", "off", NULL }, "\"full\"" },
	{ "halo2.physics_engine", { "classic", "rukus", NULL }, "\"classic\"" },
#endif
	{ "display.ray_tracing", { "off", "shadows", "ao", "gi", NULL }, "\"off\"" },
	{ "display.ray_tracing_quality", { "auto", "low", "medium", "high", NULL }, "\"auto\"" },
	{ "display.glow", { "off", "on", "shafts", NULL }, "\"off\"" },
	{ "display.lighting", { "xbox", "enhanced", "max", NULL }, NULL },
#if HALO_MPBOTS
	{ "mpbots.skill", { "easy", "normal", "heroic", "legendary", "mixed", NULL }, "\"normal\"" },
	{ "mpbots.teams", { "even", "against", NULL }, "\"even\"" },
	{ "mpbots.routes", { "direct", "lanes", "mixed", NULL }, "\"direct\"" },
#endif
	{ "launcher.show_at_start", { "when_needed", "always", NULL }, "\"when_needed\"" },
	{ "launcher.game_list", { "list", "shelf", NULL }, "\"list\"" },
	{ "launcher.mode_choice", { "ask", "default", NULL }, "\"ask\"" },
#ifndef HALO_CONSOLE_NO_UPDATER
	{ "update.channel", { "release", "testing", "nightly", NULL }, "\"release\"" },
#endif
};

#define NUMBER_OF_CONFIG_WORDS (sizeof(config_words) / sizeof(config_words[0]))

/* an older version's value of a word setting, read as the word that took
its place (a setting that was true or false: the file's true and false are
taken as these words' "true" and "false": config_set_from_file) */
static const struct
{
	const char *name;
	const char *old_word;
	const char *word;
} config_old_words[] =
{
	{ "network.join_from_clipboard", "true", "always" },
	{ "network.join_from_clipboard", "false", "never" },
	/* (on or off until v0.9.1; on was the time left) */
	{ "display.match_timer", "true", "remaining" },
	{ "display.match_timer", "false", "off" },
	{ "display.match_timer", "1", "remaining" },
	{ "display.match_timer", "0", "off" },
};

#define NUMBER_OF_CONFIG_OLD_WORDS (sizeof(config_old_words) / sizeof(config_old_words[0]))

/* whether the setting once was true or false, which the file may still say */
static int config_was_boolean(const char *name)
{
	size_t index;

	for (index = 0; index < NUMBER_OF_CONFIG_OLD_WORDS; index++)
	{
		if (!strcmp(config_old_words[index].name, name))
			return 1;
	}
	return 0;
}

/* the word settings' values as their readers compare them (lowercase:
"Borderless" is "borderless"), and the log told of one that is none of
its words */
static void config_check_words(void)
{
	size_t word_index;

	for (word_index = 0; word_index < NUMBER_OF_CONFIG_WORDS; word_index++)
	{
		long index = config_setting_index(config_words[word_index].name);
		const char *const *words = config_words[word_index].words;
		struct config_value *value;
		char list[160] = "";
		size_t word;

		if (index < 0 || !(config_settings[index].platforms & CONFIG_PLATFORM))
			continue;
		value = &config_values[index];
		for (word = 0; word < NUMBER_OF_CONFIG_OLD_WORDS; word++)
		{
			if (!strcmp(config_old_words[word].name, config_words[word_index].name) &&
				!SDL_strncasecmp(value->string, config_old_words[word].old_word, strlen(config_old_words[word].old_word) + 1))
			{
				free(value->string);
				value->string = strdup(config_old_words[word].word);
				break;
			}
		}
		for (word = 0; words[word] && SDL_strncasecmp(value->string, words[word], strlen(words[word]) + 1); word++)
		{
		}
		if (words[word])
		{
			if (strcmp(value->string, words[word]))
			{
				free(value->string);
				value->string = strdup(words[word]);
			}
			continue;
		}
		if (!config_words[word_index].otherwise)
			continue;
		/* ("a", "b" or "c", and "or empty" for "") */
		for (word = 0; words[word]; word++)
		{
			size_t length = strlen(list);

			if (!words[word][0])
				continue;
			snprintf(list + length, sizeof(list) - length, "%s\"%s\"",
				!length ? "" : !words[word + 1] && words[0][0] ? " or " : ", ", words[word]);
		}
		if (!words[0][0])
			snprintf(list + strlen(list), sizeof(list) - strlen(list), " or empty");
		platform_log("settings: %s = \"%s\" is not %s; using %s", config_words[word_index].name, value->string, list,
			config_words[word_index].otherwise);
	}
}

/* the most lines of a file that cannot be read that are skipped to read
the rest */
#define CONFIG_MAXIMUM_SKIPPED_LINES 16

/* the line a parse error is on ("(line 12) ..."), or 0 */
static int config_error_line(const char *message)
{
	const char *at = strstr(message, "(line ");
	int line = 0;

	if (!at || sscanf(at, "(line %d)", &line) != 1)
		return 0;
	return line;
}

/* the line of text that cannot be read, said in the log with what likely
makes it so, and emptied (its number kept for the lines after it): returns
whether it was there */
static int config_skip_line(char *text, int line_number, const char *message)
{
	char *line = text, *end, *value, *value_end;
	const char *reason = strchr(message, ')');
	char key[64] = "";
	char hint[160] = "";
	int number;

	for (number = 1; number < line_number && *line; number++)
		line += strcspn(line, "\n") + (line[strcspn(line, "\n")] ? 1 : 0);
	if (number != line_number || !*line)
		return 0;
	end = line + strcspn(line, "\n");
	reason = reason ? reason + 1 : message;
	while (*reason == ' ')
		reason++;
	/* "key = value": the value as written, to the end of the line or a
	comment */
	value = memchr(line, '=', (size_t)(end - line));
	if (value)
	{
		char *key_start = line, *key_end = value;

		while (key_start < key_end && (*key_start == ' ' || *key_start == '\t'))
			key_start++;
		while (key_end > key_start && (key_end[-1] == ' ' || key_end[-1] == '\t'))
			key_end--;
		snprintf(key, sizeof(key), "%.*s", (int)(key_end - key_start), key_start);
		value++;
		while (value < end && (*value == ' ' || *value == '\t'))
			value++;
		value_end = value + strcspn(value, "#\n");
		if (value_end > end)
			value_end = end;
		while (value_end > value && (value_end[-1] == ' ' || value_end[-1] == '\t' || value_end[-1] == '\r'))
			value_end--;
		if ((value_end - value == 4 && !SDL_strncasecmp(value, "true", 4)) ||
			(value_end - value == 5 && !SDL_strncasecmp(value, "false", 5)))
		{
			snprintf(hint, sizeof(hint), ": true and false are lowercase, %s = %.*s", key, (int)(value_end - value),
				value_end - value == 4 ? "true" : "false");
		}
		else if (value < value_end && isalpha((unsigned char)*value))
		{
			snprintf(hint, sizeof(hint), ": text needs quotes, %s = \"%.*s\"", key, (int)(value_end - value), value);
		}
	}
	platform_log("config.toml line %d cannot be read (%s), so it is skipped%s", line_number, reason, hint);
	memset(line, ' ', (size_t)(end - line));
	return 1;
}

#if !defined(HALO_ANDROID) && !defined(HALO_XBOX_CONSOLE)
/* a config.toml the game never reads, likely edited in its place: said in
the log, with the one it reads (path) */
static void config_report_unread(const char *path)
{
	char other[1100];
#ifdef __APPLE__
	/* beside the application, or in it (the game's is in Application
	Support) */
	const char *base = SDL_GetBasePath();
	const char *bundle = base ? strstr(base, ".app/Contents/") : NULL;

	if (bundle)
	{
		const char *folder_end = bundle;

		while (folder_end > base && folder_end[-1] != '/')
			folder_end--;
		snprintf(other, sizeof(other), "%sconfig.toml", base);
		if (SDL_GetPathInfo(other, NULL))
			platform_log("settings: %s is not read; the game's settings are %s", other, path);
		snprintf(other, sizeof(other), "%.*sconfig.toml", (int)(folder_end - base), base);
		if (SDL_GetPathInfo(other, NULL))
			platform_log("settings: %s is not read; the game's settings are %s", other, path);
	}
#elif !defined(_WIN32)
	/* in the folder the game was started from, when that is not the
	executable's (the game's is beside the executable) */
	char folder[1024];

	if (getcwd(folder, sizeof(folder)))
	{
		snprintf(other, sizeof(other), "%s/config.toml", folder);
		if (strcmp(other, path) && SDL_GetPathInfo(other, NULL))
		{
			SDL_PathInfo mine, theirs;

			/* (the same file by another name is the one read) */
			if (!SDL_GetPathInfo(path, &mine) || !SDL_GetPathInfo(other, &theirs) ||
				mine.size != theirs.size || mine.modify_time != theirs.modify_time)
			{
				platform_log("settings: %s is not read; the game's settings are %s", other, path);
			}
		}
	}
#endif
	/* the file saved with .txt after it, by an editor that adds it (and
	Windows Explorer hides it) */
	snprintf(other, sizeof(other), "%s.txt", path);
	if (SDL_GetPathInfo(other, NULL))
	{
#ifdef _WIN32
		platform_log("settings: %s is not read: Windows saved it as config.toml.txt; rename it to config.toml", other);
#else
		platform_log("settings: %s is not read; rename it to config.toml", other);
#endif
	}
}
#endif

/* the passwords a file may hold instead of their variable (a container's
secrets): <variable>_FILE names it, and its first line is the value */
static const char *const config_secret_files[] =
{
	"server.password", "server.web_password", "server.web_owner_password", "server.web_moderator_password",
	"server.web_viewer_password",
};
#define NUMBER_OF_CONFIG_SECRET_FILES (sizeof(config_secret_files) / sizeof(config_secret_files[0]))

/* the value of the setting's <variable>_FILE (read once, at the first
question: a file changed after the start is not read again), NULL if
there is none, it cannot be read or its first line is empty */
static const char *config_environment_file(const struct config_setting *setting)
{
	static char values[NUMBER_OF_CONFIG_SECRET_FILES][512];
	static signed char read[NUMBER_OF_CONFIG_SECRET_FILES];
	size_t index;

	for (index = 0; index < NUMBER_OF_CONFIG_SECRET_FILES && strcmp(config_secret_files[index], setting->name); index++)
	{
	}
	if (index == NUMBER_OF_CONFIG_SECRET_FILES || !setting->environment)
		return NULL;
	if (!read[index])
	{
		char variable[96];
		const char *path;
		char *text;
		size_t size = 0, length;

		read[index] = -1;
		snprintf(variable, sizeof(variable), "%s_FILE", setting->environment);
		path = getenv(variable);
		if (!path || !path[0])
			return NULL;
		text = config_read_file(path, &size);
		if (!text)
		{
			platform_log("settings: %s names %s, which cannot be read: %s is not set by it", variable, path,
				setting->name);
			return NULL;
		}
		/* (the first line, its CR and LF off) */
		length = strcspn(text, "\n");
		if (length && text[length - 1] == '\r')
			length--;
		if (length >= sizeof(values[index]))
		{
			platform_log("settings: the first line of %s (%s) is longer than %d characters: %s is not set by it",
				path, variable, (int)sizeof(values[index]) - 1, setting->name);
			length = 0;
		}
		memcpy(values[index], text, length);
		values[index][length] = 0;
		memset(text, 0, size);
		free(text);
		read[index] = length ? 1 : -1;
	}
	return read[index] > 0 ? values[index] : NULL;
}

/* a setting's environment variable, NULL if it is not set; a dedicated
server's settings' empty ones are not set either (a panel passes every
variable it has, empty ones too: an empty password must not stand for one).
A password's variable that is not set may be read from its file
(<variable>_FILE: config_environment_file) */
static const char *config_environment(const struct config_setting *setting)
{
	/* (ChupathingyCE's config_getenv: an older name of the variable too) */
	const char *environment = config_getenv(setting->environment);

	if (environment && !environment[0] &&
		(setting->platforms == _platform_server || !strcmp(setting->name, "network.public_address")))
	{
		environment = NULL;
	}
	if (!environment)
		environment = config_environment_file(setting);
	return environment;
}

#if !defined(HALO_ANDROID) && !defined(HALO_WEB)
/* a dedicated server (port/linux/src/server_mode.c) has no window, sound,
microphone or player, never asks anything, and is reached only as its
settings say, whatever the file and the environment say of these (for this
run: nothing of it is written) */
/* halo --probe: no window, sound, update, Discord or menus' test; the
network test's probe, and a deadline (internet play as set: on by default,
which an invite needs) */
static void config_apply_probe_mode(void)
{
	static const char *const forced[][2] =
	{
		{ "debug.null_renderer", "true" },
		{ "debug.hidden_window", "true" },
		{ "display.fullscreen", "false" },
		{ "audio.enabled", "false" },
		{ "audio.voice_chat", "off" },
		{ "network.join_from_clipboard", "false" },
		{ "update.auto", "false" },
		{ "crash_reports.upload", "no" },
		{ "discord.application_id", "" },
		{ "debug.network_test", "probe" },
		{ "server.enabled", "false" },
		{ "debug.test_input", "" },
		{ "debug.menu_open", "" },
		{ "debug.exit_after", "45" },
	};
	size_t index;

	for (index = 0; index < sizeof(forced) / sizeof(forced[0]); index++)
	{
		long found = config_setting_index(forced[index][0]);

		if (found >= 0)
			config_set_from_text(&config_values[found], config_settings[found].type, forced[index][1]);
	}
}

static void config_apply_server_mode(void)
{
	static const char *const forced[][2] =
	{
		{ "server.enabled", "true" },
		{ "debug.null_renderer", "true" },
		{ "debug.hidden_window", "true" },
		{ "display.fullscreen", "false" },
		{ "display.vsync", "false" },
		{ "display.interpolation", "false" },
		{ "display.high_res_hud", "false" },
		{ "display.hud_safe_zone", "xbox" },
		{ "display.high_res_text", "false" },
		{ "display.high_res_text_fields", "false" },
		{ "display.anti_aliasing", "off" },
		{ "audio.enabled", "false" },
		{ "audio.voice_chat", "off" },
		{ "network.join_from_clipboard", "false" },
		{ "update.auto", "false" },
		{ "crash_reports.upload", "no" },
		{ "discord.application_id", "" },
		{ "debug.network_test", "" },
		{ "debug.test_input", "" },
		{ "debug.menu_open", "" },
	};
	const char *tunnel_port = getenv("HALO_NET_TUNNEL_PORT");
	size_t index;

	for (index = 0; index < sizeof(forced) / sizeof(forced[0]); index++)
	{
		long found = config_setting_index(forced[index][0]);

		if (found >= 0)
			config_set_from_text(&config_values[found], config_settings[found].type, forced[index][1]);
	}
	/* (the tunnel's port fixed, Halo PC's 2302, unless one is given: a
	server's players and firewall need to know it; a router asked to
	forward it only as server.upnp says) */
	if ((!tunnel_port || !*tunnel_port) && !config_values[config_setting_index("network.tunnel_port")].integer)
		config_values[config_setting_index("network.tunnel_port")].integer = 2302;
	config_values[config_setting_index("network.allow_upnp")].boolean =
		config_values[config_setting_index("server.upnp")].boolean;
}
#endif

static void config_load(void)
{
	char path[1024];
	size_t size = 0;
	char *text;
	size_t index;

	for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
	{
		const char *default_value = config_settings[index].default_value;

		if (config_settings[index].type == _config_string)
		{
			/* written as a TOML basic string without escapes */
			size_t length = strlen(default_value);

			config_values[index].string = length >= 2 ? config_copy(default_value + 1, length - 2) : strdup("");
		}
		else
		{
			config_set_from_text(&config_values[index], config_settings[index].type, default_value);
		}
	}

	config_path(path, sizeof(path));
#if !defined(HALO_ANDROID) && !defined(HALO_XBOX_CONSOLE)
	config_report_unread(path);
	/* (port, this fork: the web build reads no command line,
	config_argument) */
#ifndef HALO_WEB
	/* (a dedicated server's file has its settings too: asked for by the
	command line or the environment, or by the file's server.enabled; a
	probe is never one, whatever they say) */
	config_probe_mode = config_argument("--probe", NULL, 0);
#ifdef HALO_OPENXR
	config_vr_command_line = !config_probe_mode && config_argument("--vr", NULL, 0);
#endif
	{
		const char *environment = getenv("HALO_SERVER");

		config_server_mode = !config_probe_mode && (config_argument("--server", NULL, 0) ||
			(environment && config_environment_set(environment)));
	}
	/* (a run that only answers its command line, halo --version, writes no
	settings: the file read is left as it is) */
	config_answer_only = config_argument("--help", NULL, 0) || config_argument("--version", NULL, 0) ||
		config_argument("--keygen", NULL, 0) || config_argument("--sign", NULL, 0) ||
		config_discovery_query() || config_probe_mode;
#endif
#endif
	text = config_read_settings(path, &size);
	if (text)
	{
		char *joined = config_join_sections(text);
		toml_result_t result;
		int skipped = 0;

		if (joined)
		{
			free(text);
			text = joined;
			size = strlen(text);
		}
		result = toml_parse(text, (int)size);
		/* (a line that cannot be read is skipped, in memory, so that the
		rest is) */
		while (!result.ok && skipped < CONFIG_MAXIMUM_SKIPPED_LINES &&
			config_skip_line(text, config_error_line(result.errmsg), result.errmsg))
		{
			toml_free(result);
			result = toml_parse(text, (int)strlen(text));
			skipped++;
		}
		if (result.ok)
		{
			/* A blank or comment-only starter file has no old profile settings. */
			int new_config = !skipped && result.toptab.u.tab.size == 0;
			char *updated = config_update_layout(text, result.toptab);
			char *completed;

			if (joined && !skipped && !config_answer_only)
			{
				if (config_write_file(path, text, 0))
					platform_log("settings: joined the sections %s had twice", path);
				else
					platform_log("settings: cannot write %s", path);
			}
			if (updated)
			{
				/* (read as it is now, the defaults it gave up taking effect) */
				toml_result_t updated_result = toml_parse(updated, (int)strlen(updated));

				if (updated_result.ok)
				{
					toml_free(result);
					free(text);
					result = updated_result;
					text = updated;
				}
				else
				{
					toml_free(updated_result);
					free(updated);
					updated = NULL;
				}
			}
			{
				/* (a value that was an older version's default, followed) */
				char *followed = config_follow_old_defaults(text, result.toptab);
				toml_result_t followed_result;

				if (followed)
				{
					followed_result = toml_parse(followed, (int)strlen(followed));
					if (followed_result.ok)
					{
						toml_free(result);
						free(text);
						result = followed_result;
						text = followed;
						updated = text;
					}
					else
					{
						toml_free(followed_result);
						free(followed);
					}
				}
			}
			{
				/* (a value under a setting's older name, forwarded) */
				char *forwarded = config_forward_renamed(text, result.toptab);
				toml_result_t forwarded_result;

				if (forwarded)
				{
					forwarded_result = toml_parse(forwarded, (int)strlen(forwarded));
					if (forwarded_result.ok)
					{
						toml_free(result);
						free(text);
						result = forwarded_result;
						text = forwarded;
						updated = text;
					}
					else
					{
						toml_free(forwarded_result);
						free(forwarded);
					}
				}
			}
			if (!new_config)
				config_find_new_defaults(text, result.toptab);
			for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
			{
				config_set_from_file(&config_values[index], &config_settings[index], result.toptab);
				config_given[index] = toml_seek(result.toptab, config_settings[index].name).type != TOML_UNKNOWN;
			}
			/* (until the player is asked, the values stay what they were: the
			new defaults take effect only when they say so) */
			for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
			{
				if (config_pending[index])
				{
					char old[64];

					config_unquote(config_pending_old[index], old, sizeof(old));
					/* (the string read a moment ago: no caller holds it yet) */
					if (config_settings[index].type == _config_string)
						free(config_values[index].string);
					config_set_from_text(&config_values[index], config_settings[index].type, old);
				}
			}
#if !defined(HALO_ANDROID) && !defined(HALO_WEB)
			if (config_values[config_setting_index("server.enabled")].boolean && !config_probe_mode)
				config_server_mode = 1;
#endif
			config_report_unknown_keys(result.toptab);
			platform_log("settings: %s", path);
			completed = skipped ? NULL : config_add_missing(text, result.toptab);
			config_report_commented(completed ? completed : text, result.toptab);
			/* (a file with lines skipped is left as the player wrote it, to
			be fixed) */
			if (skipped)
			{
				platform_log("settings: %d line%s of config.toml skipped; every other setting in it is used", skipped,
					skipped == 1 ? "" : "s");
			}
			/* (nothing written by a run that only answers its command line) */
			else if (!config_answer_only && (completed || updated) &&
				!config_write_file(path, completed ? completed : text, 0))
			{
				platform_log("settings: cannot write %s", path);
			}
			free(completed);
		}
		else
		{
			platform_log("config.toml cannot be read (%s): every setting is at its default until that is fixed "
				"(a word value needs quotes: menus = \"pc\")", result.errmsg);
		}
		toml_free(result);
		free(text);
	}
	else if (!config_answer_only && size != (size_t)-1)
	{
		char *defaults = config_default_text();

		if (defaults && config_write_file(path, defaults, 1))
			platform_log("settings: wrote the defaults to %s", path);
		else
			platform_log("settings: cannot write %s; using the defaults", path);
		free(defaults);
	}

	/* (the console has no environment) */
#ifndef HALO_XBOX_CONSOLE
	for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
	{
		const struct config_setting *setting = &config_settings[index];
		const char *environment = config_environment(setting);

		/* (one set to "", "0", "false", "no" or "off" is as if it were not:
		HALO_LOG_ADDRESSES=0 never turns a setting on) */
		if (!environment || (setting->environment_style != _environment_value && !config_environment_set(environment)))
			continue;
		config_given[index] = 1;
		switch (setting->environment_style)
		{
		case _environment_value:
			config_set_from_text(&config_values[index], setting->type, environment);
			break;
		case _environment_set_is_true:
			config_values[index].boolean = 1;
			break;
		case _environment_set_is_false:
			config_values[index].boolean = 0;
			break;
		}
	}
	for (index = 0; index < NUMBER_OF_CONFIG_ENVIRONMENT_ALIASES; index++)
	{
		const char *environment = getenv(config_environment_aliases[index].environment);
		long setting = config_setting_index(config_environment_aliases[index].name);

		if (!environment || !config_environment_set(environment) || setting < 0 ||
			config_settings[setting].type != _config_boolean)
		{
			continue;
		}
		config_values[setting].boolean = 1;
		config_given[setting] = 1;
	}
#endif
#ifndef HALO_CONSOLE_NO_UPDATER
	/* (a packaged install's package manager updates it: update.auto is off
	and stays off, packaged_install.h; whether the game still looks for a
	new version to say so is the file's or the environment's choice) */
	if (platform_packaged())
	{
		long update = config_setting_index("update.auto");

		if (update >= 0)
		{
			packaged_update_check = config_values[update].boolean;
			config_values[update].boolean = 0;
			config_given[update] = 1;
			platform_log("settings: a packaged install: update.auto is off (the package manager updates the game)");
		}
	}
#endif
#if !defined(HALO_ANDROID) && !defined(HALO_WEB)
	if (config_server_mode)
		config_apply_server_mode();
	else if (config_probe_mode)
		config_apply_probe_mode();
#endif
#if defined(HALO_BGFX) && !defined(__APPLE__) && !defined(HALO_ANDROID)
	{
		long renderer = config_setting_index("display.renderer");
		/* Give the setup UI and renderer the same canonical value. */
		if (renderer >= 0 && config_values[renderer].string &&
			strcmp(config_values[renderer].string, "vulkan") == 0)
		{
			char *canonical = strdup("bgfx");
			if (canonical)
			{
				free(config_values[renderer].string);
				config_values[renderer].string = canonical;
			}
		}
	}
#endif
	config_check_words();
#if !defined(HALO_ANDROID) && !defined(HALO_XBOX_CONSOLE)
	{
		long mode = config_setting_index("display.mode");
		long fullscreen = config_setting_index("display.fullscreen");

		/* (said once: which of the two the window follows) */
		const char *value = config_values[mode].string;

		if ((!strcmp(value, "fullscreen") || !strcmp(value, "borderless") || !strcmp(value, "windowed")) &&
			config_given[fullscreen])
		{
			platform_log("settings: display.mode = \"%s\" is used; display.fullscreen is ignored",
				config_values[mode].string);
		}
	}
#endif
}

/* a setting's value as text, as config_text has it (with config_lock held) */
static void config_value_as_text(long index, char *text, size_t size)
{
	const struct config_value *value = &config_values[index];

	switch (config_settings[index].type)
	{
	case _config_boolean:
		snprintf(text, size, "%s", value->boolean ? "true" : "false");
		break;
	case _config_integer:
		snprintf(text, size, "%ld", value->integer);
		break;
	case _config_real:
		snprintf(text, size, "%.15g", value->real);
		break;
	case _config_string:
		snprintf(text, size, "%s", value->string ? value->string : "");
		break;
	}
}

/* a setting's default as text, a string's without its quotes */
static void config_default_as_text(long index, char *text, size_t size)
{
	const char *value = config_settings[index].default_value;
	size_t length = strlen(value);

	if (config_settings[index].type == _config_string && length >= 2 && value[0] == '"')
		snprintf(text, size, "%.*s", (int)(length - 2), value + 1);
	else
		snprintf(text, size, "%s", value);
}

/* a setting set from text, a string only when it differs (the old one is
kept, not freed: config_set_from_text) */
static void config_value_set_text(long index, const char *text)
{
	char now[64];

	config_value_as_text(index, now, sizeof(now));
	if (!strcmp(now, text))
		return;
	config_set_from_text(&config_values[index], config_settings[index].type, text);
}

enum
{
	_lighting_xbox,
	_lighting_enhanced,
	_lighting_max,
	NUMBER_OF_LIGHTING_LEVELS
};

static const char *const config_lighting_levels[NUMBER_OF_LIGHTING_LEVELS] = { "xbox", "enhanced", "max" };

static const struct
{
	const char *name;
	/* the log's name for it */
	const char *short_name;
	const char *level[NUMBER_OF_LIGHTING_LEVELS];
} config_lighting_knobs[] =
{
#ifndef HALO_CONSOLE_NO_LIGHT_EFFECTS
	{ "display.light_effects", "light_effects", { "off", NULL, NULL } },
#endif
	{ "display.doors_block_light", "doors_block_light", { "false", NULL, NULL } },
	{ "display.per_pixel_lighting", "per_pixel", { NULL, NULL, "true" } },
#if defined(HALO_PORT_MODERN_LIGHTING) || defined(HALO_ANDROID) || (defined(__APPLE__) && defined(HALO_BGFX))
	{ "display.glow", "glow", { NULL, NULL, "on" } },
#endif
};

#define NUMBER_OF_LIGHTING_KNOBS (sizeof(config_lighting_knobs) / sizeof(config_lighting_knobs[0]))

/* the level now (config_lighting_apply), -1 on a build without
display.lighting; and whether the player chose it */
static int config_lighting_now = -1;
static int config_lighting_chosen;
/* a lighting knob's setting, or -1 for one that is not this build's */
static long config_lighting_setting(size_t knob)
{
	long index = config_setting_index(config_lighting_knobs[knob].name);

	return index >= 0 && (config_settings[index].platforms & CONFIG_PLATFORM) ? index : -1;
}

static void config_lighting_apply(void)
{
	long setting = config_setting_index("display.lighting");
	int level;
	size_t knob;

	config_lighting_now = -1;
#ifdef HALO_SERVER
	return;
#endif
	if (setting < 0 || !(config_settings[setting].platforms & CONFIG_PLATFORM))
		return;
	for (level = 0; level < NUMBER_OF_LIGHTING_LEVELS; level++)
	{
		if (!SDL_strncasecmp(config_values[setting].string, config_lighting_levels[level],
			strlen(config_lighting_levels[level]) + 1))
		{
			break;
		}
	}
	if (level == NUMBER_OF_LIGHTING_LEVELS)
	{
		level = _lighting_enhanced;
		platform_log("lighting: display.lighting = \"%s\" is not \"xbox\", \"enhanced\" or \"max\"; using \"%s\"",
			config_values[setting].string, config_lighting_levels[level]);
		config_value_set_text(setting, config_lighting_levels[level]);
	}
	config_lighting_now = level;
	config_lighting_chosen = config_touched[setting] > 0 || (!config_touched[setting] && config_given[setting]);
	for (knob = 0; knob < NUMBER_OF_LIGHTING_KNOBS; knob++)
	{
		long index = config_lighting_setting(knob);
		int given;

		if (index < 0)
			continue;
		given = config_touched[index] > 0 || (!config_touched[index] && config_given[index]);
		if (given || config_pending[index])
			continue;
		{
			const char *value = config_lighting_knobs[knob].level[level];
			char fallback[64];

			config_default_as_text(index, fallback, sizeof(fallback));
			config_value_set_text(index, value ? value : fallback);
		}
	}
}


static void config_lighting_changed(const char *name)
{
	size_t i;

	if (!strcmp(name, "display.lighting"))
	{
		config_lighting_apply();
		return;
	}
	for (i = 0; i < NUMBER_OF_LIGHTING_KNOBS; i++)
		if (!strcmp(name, config_lighting_knobs[i].name))
		{
			config_lighting_apply();
			return;
		}
}

/* the file read, the first time a setting is asked for */
static void config_ensure_loaded(void)
{
	pthread_mutex_lock(&config_lock);
	if (!config_loaded)
	{
		config_load();
		config_lighting_apply();
		config_loaded = 1;
	}
	pthread_mutex_unlock(&config_lock);
}

static const struct config_value *config_value(const char *name, enum config_type type)
{
	static const struct config_value none = { 0, 0, 0.0, "" };
	long index;

	config_ensure_loaded();
	index = config_setting_index(name);
	if (index < 0 || config_settings[index].type != type)
	{
		/* (said once a name: code asking every frame for a setting this build
		doesn't have once filled the log, and the disk, with the line) */
		static char said[32][64];
		static long said_count;
		long i;
		int known = 0;

		pthread_mutex_lock(&config_lock);
		for (i = 0; i < said_count && !known; i++)
			known = strncmp(said[i], name, sizeof(said[i]) - 1) == 0;
		if (!known && said_count < (long)(sizeof(said) / sizeof(said[0])))
		{
			strncpy(said[said_count], name, sizeof(said[said_count]) - 1);
			said_count++;
		}
		/* (past the first 32 names, none: a flood of different names is no
		better than one name's) */
		else if (!known)
		{
			known = 1;
		}
		pthread_mutex_unlock(&config_lock);
		if (!known)
			platform_log("settings: no %s setting %s", type == _config_string ? "string" : "such", name);
		return &none;
	}
#ifdef HALO_XBOX_CONSOLE
	/* (the shared code's settings the console has none of: empty, 0 or
	false, as before it had config.toml; the first few said in the log) */
	if (!(config_settings[index].platforms & CONFIG_PLATFORM))
	{
		/* (each setting said once, not at each read: the scoreboard asks
		every frame) */
		static unsigned char reported[1024];

		if (index < (long)sizeof(reported) && !reported[index])
		{
			reported[index] = 1;
			platform_log("settings: %s is not one of the console's; read as empty", name);
		}
		return &none;
	}
#endif
	/* (a title's value for this session: config_override) */
	if (config_overridden[index])
		return &config_override_values[index];
	return &config_values[index];
}

/* sets a setting for this run only, from its value as text, as its
environment variable does: config.toml is not changed (the console's old
switch files, port/xbox/src/xbox_config.c) */
int config_set(const char *name, const char *value)
{
	long index = config_setting_index(name);

	if (index < 0)
		return 0;
	/* (the file read first, so that it does not overwrite this) */
	config_value(name, config_settings[index].type);
	pthread_mutex_lock(&config_lock);
	config_set_from_text(&config_values[index], config_settings[index].type, value);
	config_given[index] = 1;
	config_touched[index] = 1;
	config_lighting_changed(name);
	config_change_count++;
	pthread_mutex_unlock(&config_lock);
	return 1;
}

/* ---------- writing a setting */

/* the longest string config_write takes */
#define CONFIG_MAXIMUM_WRITTEN_STRING 4096

/* Retire the older playlist choice on the first explicit Map Downloads
 * write or reset, including the Gearbox menu, launcher and browser prompts.
 * Both keys belong to the same locked, atomic config file replacement. */
static int config_retire_playlist_choice(const char *name)
{
	long older;

	if (strcmp(name, "network.map_downloads"))
		return 0;
	older = config_setting_index("network.playlist_downloads");
	if (older < 0)
		return 0;
	config_touched[older] = -1;
	return 1;
}

static char *config_reset_playlist_line(char *text)
{
	if (text && config_text_has_key(text, "network.playlist_downloads", 0))
	{
		char *changed = config_text_with_line(text, "network.playlist_downloads", "# playlist_downloads = \"ask\"\n");
		free(text);
		return changed;
	}
	return text;
}

/* sets a setting, for now and in config.toml, from its value as text
("true", "60", "1.5", "all"): its line there is changed (or added, or the
line at its default taken out of its comment, now that the player chose
it), the rest of the file kept as it is */
int config_write(const char *name, const char *value)
{
	const char *dot = strchr(name, '.');
	long index = config_setting_index(name);
	char section[64], key[64], path[1024];
	size_t size = 0, line_size;
	char *text, *changed, *line_text;
	int succeeded, retire_playlist;

	/* (a string as long as a server's rotation, server_rotation.h's
	SERVER_ROTATION_MAXIMUM_TEXT; any other value is a word or a number) */
	if (index < 0 || !dot || (size_t)(dot - name) >= sizeof(section) ||
		strlen(value) > (config_settings[index].type == _config_string ? CONFIG_MAXIMUM_WRITTEN_STRING : 256))
	{
		return 0;
	}
	/* (the line: its key, and its value with each character escaped as
	\uXXXX at most) */
	line_size = strlen(dot + 1) + 6 * strlen(value) + 64;
	line_text = malloc(line_size);
	if (!line_text)
		return 0;
	/* (the file read first, as the other settings are) */
	config_value(name, config_settings[index].type);
#ifndef HALO_CONSOLE_NO_UPDATER
	if (platform_packaged() && !strcmp(name, "update.auto"))
	{
		platform_log("settings: update.auto stays off in a packaged install");
		free(line_text);
		return 0;
	}
#endif
	pthread_mutex_lock(&config_lock);
	config_set_from_text(&config_values[index], config_settings[index].type, value);
	config_touched[index] = 1;
	config_lighting_changed(name);
	retire_playlist = config_retire_playlist_choice(name);
	/* (a run that only answers its command line, a probe's too, writes
	nothing: the value is this run's alone) */
	if (config_answer_only)
	{
		config_change_count++;
		pthread_mutex_unlock(&config_lock);
		free(line_text);
		return 1;
	}
	snprintf(section, sizeof(section), "%.*s", (int)(dot - name), name);
	snprintf(key, sizeof(key), "%s", dot + 1);
	switch (config_settings[index].type)
	{
	case _config_boolean:
		snprintf(line_text, line_size, "%s = %s\n", key, config_values[index].boolean ? "true" : "false");
		break;
	case _config_integer:
		snprintf(line_text, line_size, "%s = %ld\n", key, config_values[index].integer);
		break;
	case _config_real:
		/* (with its point: TOML reads 1 as an integer) */
		snprintf(line_text, line_size, "%s = %.15g", key, config_values[index].real);
		if (!strpbrk(line_text + strlen(key) + 3, ".en"))
			strcat(line_text, ".0");
		strcat(line_text, "\n");
		break;
	case _config_string:
	{
		char *end = line_text + snprintf(line_text, line_size, "%s = \"", key);
		const char *character;

		/* (a TOML basic string: quotes and backslashes escaped, and control
		characters, so that a value cannot end its line) */
		for (character = config_values[index].string; *character; character++)
		{
			if ((unsigned char)*character < 0x20 || *character == 0x7F)
			{
				end += sprintf(end, "\\u%04x", (unsigned)(unsigned char)*character);
				continue;
			}
			if (*character == '"' || *character == '\\')
				*end++ = '\\';
			*end++ = *character;
		}
		strcpy(end, "\"\n");
		break;
	}
	}
	config_path(path, sizeof(path));
	text = config_read_settings(path, &size);
	changed = size == (size_t)-1 ? NULL : config_text_with_line(text ? text : "", name, line_text);
	if (retire_playlist)
		changed = config_reset_playlist_line(changed);
	succeeded = changed && config_write_file(path, changed, text == NULL);
	config_change_count++;
	pthread_mutex_unlock(&config_lock);
	free(changed);
	free(text);
	free(line_text);
	return succeeded;
}

/* the file's lines "# key = <an older default>" for a setting, at the
current default again, so that the file reads as this version writes it
(NULL if there is none) */
static char *config_refresh_commented(const char *text, const struct config_setting *setting)
{
	const char *dot = strchr(setting->name, '.');
	struct config_text out = { NULL, 0, 0 };
	char section[64], current[64] = "", buffer[256];
	const char *line;
	int changed = 0;

	snprintf(section, sizeof(section), "%.*s", (int)(dot - setting->name), setting->name);
	for (line = text; *line;)
	{
		const char *end = line + strcspn(line, "\n");
		const char *next = *end ? end + 1 : end;

		config_line_section(line, end, current, sizeof(current));
		if (!strcmp(current, section) && config_line_commented_key(line, end, dot + 1))
		{
			snprintf(buffer, sizeof(buffer), "# %s = %s\n", dot + 1, setting->default_value);
			config_append(&out, buffer);
			changed = 1;
		}
		else
		{
			char *copy = config_copy(line, (size_t)(next - line));

			if (copy)
				config_append(&out, copy);
			free(copy);
		}
		line = next;
	}
	if (!changed)
	{
		free(out.buffer);
		return NULL;
	}
	return out.buffer;
}

int config_new_defaults_pending(char *text, size_t size)
{
	size_t old;
	int count = 0;

	if (size)
		text[0] = 0;
	/* (the file read first) */
	config_value("game.defaults_answered", _config_integer);
	if (config_answer_only)
		return 0;
	pthread_mutex_lock(&config_lock);
	for (old = 0; old < NUMBER_OF_CONFIG_OLD_DEFAULTS; old++)
	{
		long index = config_old_defaults[old].change ? config_setting_index(config_old_defaults[old].name) : -1;
		size_t used = strlen(text);

		if (index >= 0 && config_pending[index] && config_pending_old[index] == config_old_defaults[old].default_value)
		{
			snprintf(text + used, size - used, "%s%s", count ? "\n" : "", config_old_defaults[old].change);
			count++;
		}
	}
	pthread_mutex_unlock(&config_lock);
	return count;
}

void config_new_defaults_answer(int use_new)
{
	int pending[NUMBER_OF_CONFIG_SETTINGS];
	const char *old_value[NUMBER_OF_CONFIG_SETTINGS];
	size_t index;
	char path[1024];

	config_value("game.defaults_answered", _config_integer);
	if (config_answer_only)
		return;
	pthread_mutex_lock(&config_lock);
	memcpy(pending, config_pending, sizeof(pending));
	memcpy(old_value, config_pending_old, sizeof(old_value));
	memset(config_pending, 0, sizeof(config_pending));
	pthread_mutex_unlock(&config_lock);
	if (use_new)
	{
		size_t size = 0;
		char *text;

		config_path(path, sizeof(path));
		text = config_read_settings(path, &size);
		if (text)
		{
			toml_result_t result = toml_parse(text, (int)size);
			char *changed = NULL;

			/* (the values an older version added beside the commented ones,
			which pinned the old defaults, taken out; the commented lines
			at the old defaults written at the new ones) */
			if (result.ok)
				changed = config_drop_added_defaults(text, result.toptab, pending);
			toml_free(result);
			for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
			{
				if (pending[index])
				{
					char *refreshed = config_refresh_commented(changed ? changed : text, &config_settings[index]);

					if (refreshed)
					{
						free(changed);
						changed = refreshed;
					}
				}
			}
			if (changed && !config_write_file(path, changed, 0))
				platform_log("settings: cannot write %s", path);
			free(changed);
			free(text);
		}
		pthread_mutex_lock(&config_lock);
		for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
		{
			if (pending[index])
			{
				char value[64];

				config_unquote(config_settings[index].default_value, value, sizeof(value));
				config_set_from_text(&config_values[index], config_settings[index].type, value);
				config_touched[index] = -1;
				platform_log("settings: %s follows this version's default (%s) now", config_settings[index].name,
					config_settings[index].default_value);
			}
		}
		config_change_count++;
		pthread_mutex_unlock(&config_lock);
	}
	else
	{
		for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
		{
			if (pending[index])
			{
				char value[64];

				config_unquote(old_value[index], value, sizeof(value));
				/* (a value an older version wrote is there already) */
				if (pending[index] == 1)
					config_write(config_settings[index].name, value);
				platform_log("settings: %s = %s is kept", config_settings[index].name, old_value[index]);
			}
		}
	}
	{
		char generation[16];

		snprintf(generation, sizeof(generation), "%d", CONFIG_DEFAULTS_GENERATION);
		config_write("game.defaults_answered", generation);
	}
}

int config_write_boolean(const char *name, int value)
{
	long index = config_setting_index(name);

	return index >= 0 && config_settings[index].type == _config_boolean && config_write(name, value ? "true" : "false");
}

/* a setting's value as text ("true", "60", "1.5", "all"): 0 if there is no
such setting */
int config_text(const char *name, char *text, size_t size)
{
	long index = config_setting_index(name);
	const struct config_value *value;

	if (index < 0)
		return 0;
	value = config_value(name, config_settings[index].type);
	switch (config_settings[index].type)
	{
	case _config_boolean:
		snprintf(text, size, "%s", value->boolean ? "true" : "false");
		break;
	case _config_integer:
		snprintf(text, size, "%ld", value->integer);
		break;
	case _config_real:
		snprintf(text, size, "%.15g", value->real);
		break;
	case _config_string:
		snprintf(text, size, "%s", value->string ? value->string : "");
		break;
	}
	return 1;
}

void config_folder(char *path, size_t size)
{
	char file[1024];
	char *separator;

	config_path(file, sizeof(file));
	separator = strrchr(file, '/');
#ifndef HALO_ANDROID
	if (!separator || (strrchr(file, '\\') && strrchr(file, '\\') > separator))
		separator = strrchr(file, '\\');
#endif
	if (separator)
		separator[1] = 0;
	else
		file[0] = 0;
	snprintf(path, size, "%s", file);
}

/* ---------- public code */

char *config_file_read(const char *path, size_t *size)
{
	return config_read_file(path, size);
}

#ifndef HALO_PORT_CONSOLE_LIMITS
/* the settings config.toml changes while the game runs, edited by hand
(Settings writes them through config_write): the volumes, which their
readers read again when config_changes moves (dsound_sdl.c,
sound_manager.c). The rest still take effect from the next start */
static const char *const config_live_settings[] =
{
	"audio.volume",
	"audio.music_volume",
	"audio.effects_volume",
};

enum
{
	/* config.toml's time looked at no more often than this (seconds; the
	C library's clock, which the dedicated server, without SDL, has too) */
	CONFIG_FOLLOW_INTERVAL_SECONDS = 1,
	/* the clock read once in this many calls to config_changes */
	CONFIG_FOLLOW_CLOCK_CALLS = 16
};

/* the clock the follow check reads: seconds, from the cheapest clock the
system has (the draw code asks config_changes for every glyph) */
static time_t config_follow_clock(void)
{
#if defined(CLOCK_MONOTONIC_RAW_APPROX)
	struct timespec now;

	if (clock_gettime(CLOCK_MONOTONIC_RAW_APPROX, &now) == 0)
		return now.tv_sec;
#elif defined(CLOCK_MONOTONIC_COARSE)
	struct timespec now;

	if (clock_gettime(CLOCK_MONOTONIC_COARSE, &now) == 0)
		return now.tv_sec;
#endif
	return time(NULL);
}

/* config.toml changed on disk since it was last looked at: its live
settings read again from it (one given by the environment kept), and
config_changes moved if any is different */
static void config_follow_file(void)
{
	static time_t looked_at;
	static posix_ulong modified, modified_nanoseconds, modified_size;
	static int looked;
	static unsigned calls_since_clock;
	static char path[1024];
	time_t now;
	struct posix_file_information info;
	size_t size = 0;
	char *text;
	toml_result_t result;
	size_t live;
	int changed = 0;

	if (!config_loaded)
		return;
	/* (config_changes is called for every glyph drawn: the clock is read
	only every few calls, and a second's wait still ends within about a
	second, the draw code calling it many times each frame) */
	if (looked && ++calls_since_clock < CONFIG_FOLLOW_CLOCK_CALLS)
		return;
	calls_since_clock = 0;
	now = config_follow_clock();
	if (looked && now - looked_at < CONFIG_FOLLOW_INTERVAL_SECONDS)
		return;
	looked_at = now;
	if (!path[0])
		config_path(path, sizeof(path));
	if (posix_stat(path, &info) != 0)
		return;
	/* (the first look keeps the file as it was read; the size too, for a
	file system whose times are whole seconds) */
	if (!looked || (info.modification_seconds == modified &&
		info.modification_nanoseconds == modified_nanoseconds && info.size_low == modified_size))
	{
		looked = 1;
		modified = info.modification_seconds;
		modified_nanoseconds = info.modification_nanoseconds;
		modified_size = info.size_low;
		return;
	}
	modified = info.modification_seconds;
	modified_nanoseconds = info.modification_nanoseconds;
	modified_size = info.size_low;
	text = config_read_settings(path, &size);
	if (!text)
		return;
	result = toml_parse(text, (int)size);
	if (result.ok)
	{
		pthread_mutex_lock(&config_lock);
		for (live = 0; live < sizeof(config_live_settings) / sizeof(config_live_settings[0]); live++)
		{
			long index = config_setting_index(config_live_settings[live]);
			const struct config_setting *setting;
			struct config_value value;

			if (index < 0)
				continue;
			setting = &config_settings[index];
			if (getenv(setting->environment))
				continue;
			memset(&value, 0, sizeof(value));
			config_set_from_text(&value, setting->type, setting->default_value);
			config_set_from_file(&value, setting, result.toptab);
			if (value.real != config_values[index].real)
			{
				config_values[index].real = value.real;
				platform_log("settings: config.toml changed: %s = %g", setting->name, value.real);
				changed = 1;
			}
		}
		if (changed)
			config_change_count++;
		pthread_mutex_unlock(&config_lock);
	}
	toml_free(result);
	free(text);
}
#else
/* (not on a console: its config.toml is edited off the console, and a look
at the disk every second is a hitch the console can do without) */
static void config_follow_file(void)
{
}
#endif

/* ---------- display.opensauce_effects, read from the two it took the
place of while it isn't set: an older file with either of them false
draws without the effects (nothing written for it) */

int config_opensauce_effects(void)
{
	long index = config_setting_index("display.opensauce_effects");
	int effects = config_boolean("display.opensauce_effects"), chosen = 0;

	/* (set: in the file or the environment, or written this run, as its
	row does, and not reset since) */
	if (index >= 0)
	{
		pthread_mutex_lock(&config_lock);
		chosen = config_touched[index] > 0 || (!config_touched[index] && config_given[index]);
		pthread_mutex_unlock(&config_lock);
	}
	if (chosen)
		return effects;
	return effects && config_boolean("display.opensauce_post_processing") && config_boolean("display.opensauce_shaders");
}
unsigned long config_changes(void)
{
	config_follow_file();
	return config_change_count;
}

int config_server_mode_enabled(void)
{
	config_value("server.enabled", _config_boolean);
	return config_server_mode;
}

int config_setting_info(int index, struct config_setting_info *info)
{
	static const char *const types[] = { "boolean", "integer", "real", "string" };
	const struct config_setting *setting;
	const char *environment;

	if (index < 0 || (size_t)index >= NUMBER_OF_CONFIG_SETTINGS)
		return 0;
	setting = &config_settings[index];
	memset(info, 0, sizeof(*info));
	info->name = setting->name;
	info->type = types[setting->type];
	info->environment = setting->environment;
	info->comment = setting->comment;
	config_default(setting->name, info->default_text, sizeof(info->default_text));
	environment = config_environment(setting);
	info->pinned = environment && (setting->environment_style == _environment_value || config_environment_set(environment));
	info->written = !(setting->platforms & _platform_old) && (setting->platforms & CONFIG_PLATFORM) != 0;
	return 1;
}

int config_reload(const char *prefix)
{
	char path[1024];
	size_t size = 0;
	size_t length = strlen(prefix);
	char *text;
	toml_result_t result;
	size_t index;

	config_ensure_loaded();
	config_path(path, sizeof(path));
	text = config_read_settings(path, &size);
	if (!text)
		return 0;
	result = toml_parse(text, (int)size);
	if (!result.ok)
	{
		platform_log("settings: %s cannot be read again (%s); the settings stay as they were", path, result.errmsg);
		toml_free(result);
		free(text);
		return 0;
	}
	pthread_mutex_lock(&config_lock);
	for (index = 0; index < NUMBER_OF_CONFIG_SETTINGS; index++)
	{
		const struct config_setting *setting = &config_settings[index];
		const char *environment = config_environment(setting);
		struct config_value value;

		/* (the setting's own: those of the environment stay its) */
		if (strncmp(setting->name, prefix, length) ||
			(environment && (setting->environment_style == _environment_value || config_environment_set(environment))))
		{
			continue;
		}
		memset(&value, 0, sizeof(value));
		if (setting->type == _config_string)
		{
			size_t default_length = strlen(setting->default_value);

			value.string = default_length >= 2 ? config_copy(setting->default_value + 1, default_length - 2) : strdup("");
		}
		else
		{
			config_set_from_text(&value, setting->type, setting->default_value);
		}
		config_set_from_file(&value, setting, result.toptab);
		/* (the old string kept, as config_set_from_text keeps it) */
		config_values[index] = value;
	}
#if !defined(HALO_ANDROID) && !defined(HALO_WEB)
	/* (what the run forces, forced again: a server started by --server
	stays one whatever the file's server.enabled says, and its router asked
	as its server.upnp now says) */
	if (config_server_mode)
		config_apply_server_mode();
	else if (config_probe_mode)
		config_apply_probe_mode();
#endif
	config_change_count++;
	pthread_mutex_unlock(&config_lock);
	toml_free(result);
	free(text);
	config_check_words();
	return 1;
}

int config_chosen(const char *name)
{
	long index = config_setting_index(name);
	int chosen;

	if (index < 0)
		return 0;
	/* (the file read first) */
	config_value(name, config_settings[index].type);
	pthread_mutex_lock(&config_lock);
	chosen = config_given[index] && !config_pending[index];
	pthread_mutex_unlock(&config_lock);
	return chosen;
}

/* Milenko, ChupathingyCE #2509. Do not forward an unanswered prompt
 * about a changed default as a deliberate choice to a child game. */
int config_setting_set(const char *name)
{
	long index = config_setting_index(name);
	int set;

	if (index < 0 || config_setting_kind(name) < 0)
		return 0;
	config_ensure_loaded();
	pthread_mutex_lock(&config_lock);
	set = !config_pending[index] &&
		(config_touched[index] > 0 || (!config_touched[index] && config_given[index]));
	pthread_mutex_unlock(&config_lock);
	return set;
}

const char *config_section_name(int index)
{
	return index >= 0 && (size_t)index < NUMBER_OF_CONFIG_SECTIONS ? config_sections[index].name : NULL;
}

/* whether launcher.mode is set (and not empty) */
static int config_launcher_mode_set(void)
{
	return config_setting_set("launcher.mode") && config_string("launcher.mode")[0];
}

/* whether launcher.mode asks (its word, "ask", in any case) */
static int config_launcher_mode_word_asks(void)
{
	return !SDL_strncasecmp(config_string("launcher.mode"), "ask", 4);
}

/* (the older two's environment variables, the tools' runs, each decide its
own part over the file's launcher.mode while HALO_LAUNCHER_MODE isn't set:
HALO_LAUNCHER_MODE_CHOICE whether it asks, HALO_LAUNCHER_DEFAULT_MODE the
mode it names) */
static int config_launcher_older_environment(const char *environment)
{
#ifndef HALO_XBOX_CONSOLE
	return !config_getenv("HALO_LAUNCHER_MODE") && config_getenv(environment);
#else
	(void)environment;
	return 0;
#endif
}

int config_launcher_mode_asks(void)
{
	if (!config_launcher_older_environment("HALO_LAUNCHER_MODE_CHOICE") && config_launcher_mode_set())
		return config_launcher_mode_word_asks();
	/* (an older file's, or its variable's: anything but "default" asks, as
	before) */
	return strcmp(config_string("launcher.mode_choice"), "default") != 0;
}

const char *config_launcher_mode_named(void)
{
	if (config_launcher_older_environment("HALO_LAUNCHER_DEFAULT_MODE"))
		return config_string("launcher.default_mode");
	if (config_launcher_mode_set() && !config_launcher_mode_word_asks())
		return config_string("launcher.mode");
	/* (while it asks, or before launcher.mode: an older file's
	launcher.default_mode, as it was read) */
	if (config_setting_set("launcher.default_mode"))
		return config_string("launcher.default_mode");
	return "";
}

int config_launcher_mode_asks_chosen(void)
{
	return !config_launcher_older_environment("HALO_LAUNCHER_MODE_CHOICE") && config_launcher_mode_set() &&
		config_launcher_mode_word_asks();
}

int config_launcher_mode_answered(void)
{
	return config_launcher_mode_set() || config_chosen("launcher.mode_choice");
}

int config_launcher_mode_choose(const char *mode)
{
	int ask = !SDL_strncasecmp(mode, "ask", 4);

	if (!*mode || !config_write("launcher.mode", ask ? "ask" : mode))
		return 0;
	/* (the older lines commented out where they are, nothing added: the
	choice decides from now on. While it asks, an older file's
	launcher.default_mode stays the one Play shows first) */
	config_reset("launcher.mode_choice");
	if (!ask)
		config_reset("launcher.default_mode");
	return 1;
}


/* Milenko, ChupathingyCE #2504. An explicit per-session playlist
 * override still wins. A commented default is not a saved choice. */
const char *config_playlist_downloads(void)
{
#ifndef HALO_XBOX_CONSOLE
	if (config_getenv("HALO_NET_PLAYLIST_DOWNLOADS"))
		return config_string("network.playlist_downloads");
#endif
	if (!config_setting_set("network.playlist_downloads"))
		return config_string("network.map_downloads");
	if (!config_setting_set("network.map_downloads"))
		return config_string("network.playlist_downloads");
	/* (both set: the stricter, never over ask over always, until MAP
	DOWNLOADS is chosen again, config_write) */
	{
		static const char *const order[] = { "never", "ask", "always" };
		const char *map = config_string("network.map_downloads"), *playlist = config_string("network.playlist_downloads");
		int map_rank = 1, playlist_rank = 1, rank;

		for (rank = 0; rank < 3; rank++)
		{
			if (!SDL_strncasecmp(map, order[rank], strlen(order[rank]) + 1))
				map_rank = rank;
			if (!SDL_strncasecmp(playlist, order[rank], strlen(order[rank]) + 1))
				playlist_rank = rank;
		}
		return order[map_rank < playlist_rank ? map_rank : playlist_rank];
	}
}

int config_default(const char *name, char *text, size_t size)
{
	long index = config_setting_index(name);
	const char *value;
	size_t length;

	if (index < 0)
		return 0;
	value = config_settings[index].default_value;
#ifndef HALO_CONSOLE_NO_UPDATER
	/* (Defaults on the settings screen: a packaged install's is off) */
	if (platform_packaged() && !strcmp(name, "update.auto"))
		value = "false";
#endif
	length = strlen(value);
	/* (a string's without its quotes: the defaults have no escapes) */
	if (config_settings[index].type == _config_string && length >= 2 && value[0] == '"')
	{
		value++;
		length -= 2;
	}
	snprintf(text, size, "%.*s", (int)length, value);
	return 1;
}

#ifndef HALO_CONSOLE_NO_UPDATER
int config_packaged_update_check(void)
{
	config_value("update.auto", _config_boolean);
	return packaged_update_check;
}
#endif

int config_loaded_yet(void)
{
	return config_loaded;
}

/* Milenko, ChupathingyCE #4109. See network_gate.h for scope and source. */
int network_online_allowed(void)
{
	return config_boolean("network.online");
}

int config_boolean(const char *name)
{
#ifdef HALO_OPENXR
	if (config_vr_command_line && !strcmp(name, "vr.enabled"))
		return 1;
#endif
	return config_value(name, _config_boolean)->boolean;
}

int halo_fixed_step(void)
{
	static int fixed_step = -1;

	if (fixed_step < 0)
		fixed_step = config_boolean("debug.fixed_step") != 0;
	return fixed_step;
}

long config_integer(const char *name)
{
	return config_value(name, _config_integer)->integer;
}

unsigned long network_client_timeout_milliseconds(void)
{
	long seconds = config_integer("network.client_timeout_seconds");

	if (seconds < 5)
		seconds = 5;
	if (seconds > 300)
		seconds = 300;
	return (unsigned long)seconds * 1000UL;
}

double config_real(const char *name)
{
	return config_value(name, _config_real)->real;
}

const char *config_string(const char *name)
{
	const char *string = config_value(name, _config_string)->string;

	return string ? string : "";
}

/* ---------- the setup screen's Settings (launcher.c, settings_rows.c) */

#if defined(HALO_HALO2) && !defined(HALO_CONSOLE_NO_CONTROLS)
/* the setting whose keys are in force for one of [controls]' actions in a
game (0 Halo, 2 Halo 2, 3 Halo 3): the game's own table's,
"controls_halo2.jump" for "controls.jump", when it names any; else
[controls]' own, as in Halo. A setting that is not [controls]' is itself. */
const char *config_game_binding(int game, const char *setting)
{
	char name[64];
	long index;

	if (!setting || (game != 2 && game != 3) || strncmp(setting, "controls.", 9))
		return setting;
	snprintf(name, sizeof(name), "controls_halo%d.%s", game, setting + 9);
	index = config_setting_index(name);
	if (index < 0 || !config_string(name)[0])
		return setting;
	return config_settings[index].name;
}
#endif

const char *config_setting_name(int index)
{
	if (index < 0 || (size_t)index >= NUMBER_OF_CONFIG_SETTINGS)
		return NULL;
	return (config_settings[index].platforms & CONFIG_PLATFORM) && !(config_settings[index].platforms & _platform_unlisted) ? config_settings[index].name : "";
}

int config_setting_kind(const char *name)
{
	long index = config_setting_index(name);

	if (index < 0 || !(config_settings[index].platforms & CONFIG_PLATFORM) ||
		(config_settings[index].platforms & _platform_unlisted))
		return -1;
	switch (config_settings[index].type)
	{
	case _config_boolean:
		return CONFIG_KIND_BOOLEAN;
	case _config_integer:
		return CONFIG_KIND_INTEGER;
	case _config_real:
		return CONFIG_KIND_REAL;
	default:
		return CONFIG_KIND_STRING;
	}
}

const char *config_setting_word(const char *name, int index)
{
	size_t word_index;
	int word;

	for (word_index = 0; word_index < NUMBER_OF_CONFIG_WORDS; word_index++)
	{
		if (strcmp(config_words[word_index].name, name))
			continue;
		for (word = 0; config_words[word_index].words[word]; word++)
		{
			if (word == index)
				return config_words[word_index].words[word];
		}
		return NULL;
	}
	return NULL;
}

int config_reset(const char *name)
{
	const char *dot = strchr(name, '.');
	long index = config_setting_index(name);
	char value[300], line_text[400], path[1024];
	size_t size = 0;
	char *text, *changed = NULL;
	int succeeded = 1, retire_playlist;

	if (index < 0 || !dot || !config_default(name, value, sizeof(value)))
		return 0;
	/* (the file read first, as the other settings are) */
	config_value(name, config_settings[index].type);
	pthread_mutex_lock(&config_lock);
	config_set_from_text(&config_values[index], config_settings[index].type, value);
	config_touched[index] = -1;
	config_lighting_changed(name);
	retire_playlist = config_retire_playlist_choice(name);
	/* Match config_write: a probe may change session state only. */
	if (config_answer_only)
	{
		config_change_count++;
		pthread_mutex_unlock(&config_lock);
		return 1;
	}
	/* (its value's line commented out at the default: it follows the
	version's default again) */
	snprintf(line_text, sizeof(line_text), "# %s = %s\n", dot + 1, config_settings[index].default_value);
	config_path(path, sizeof(path));
	text = config_read_settings(path, &size);
	if (size == (size_t)-1)
		succeeded = 0;
	else if (text)
	{
		int present = config_text_has_key(text, name, 0);
		if (present || (retire_playlist && config_text_has_key(text, "network.playlist_downloads", 0)))
		{
			changed = present ? config_text_with_line(text, name, line_text) : strdup(text);
			if (retire_playlist)
				changed = config_reset_playlist_line(changed);
			succeeded = changed && config_write_file(path, changed, 0);
		}
	}
	config_change_count++;
	pthread_mutex_unlock(&config_lock);
	free(changed);
	free(text);
	return succeeded;
}

/* ---------- display.lighting (config_lighting_apply) */

/* whether every lighting setting has a level's value (with config_lock held) */
static int config_lighting_matches(int level)
{
	size_t knob;

	for (knob = 0; knob < NUMBER_OF_LIGHTING_KNOBS; knob++)
	{
		long index = config_lighting_setting(knob);
		const char *level_value = config_lighting_knobs[knob].level[level];
		char wanted[64], value[64];

		if (index < 0)
			continue;
		if (level_value)
			snprintf(wanted, sizeof(wanted), "%s", level_value);
		else
			config_default_as_text(index, wanted, sizeof(wanted));
		config_value_as_text(index, value, sizeof(value));
		if (SDL_strncasecmp(value, wanted, sizeof(value)))
			return 0;
	}
	return 1;
}

/* The LIGHTING row's word: the level, or "custom" once a setting differs
from it. A level the player did not choose (only the preset gave it) is
the one the settings have, so a file from before display.lighting with
per-pixel lighting set by hand shows MAX; the settings stay what they are,
and nothing is written. */
const char *config_lighting_shown(void)
{
	const char *shown = "custom";
	int level;

	/* (the file read first) */
	config_value("display.lighting", _config_string);
	pthread_mutex_lock(&config_lock);
	if (config_lighting_now < 0)
	{
		pthread_mutex_unlock(&config_lock);
		return NULL;
	}
	if (config_lighting_matches(config_lighting_now))
		shown = config_lighting_levels[config_lighting_now];
	for (level = 0; !config_lighting_chosen && !strcmp(shown, "custom") && level < NUMBER_OF_LIGHTING_LEVELS; level++)
	{
		if (config_lighting_matches(level))
			shown = config_lighting_levels[level];
	}
	pthread_mutex_unlock(&config_lock);
	return shown;
}

const char *config_lighting_knob(int index)
{
	long setting;

	if (index < 0 || (size_t)index >= NUMBER_OF_LIGHTING_KNOBS)
		return NULL;
	setting = config_lighting_setting((size_t)index);
	return setting < 0 ? "" : config_settings[setting].name;
}

int config_lighting_choose(const char *level)
{
	int index, written;

	for (index = 0; index < NUMBER_OF_LIGHTING_LEVELS && SDL_strncasecmp(config_lighting_levels[index], level,
		strlen(config_lighting_levels[index]) + 1); index++)
	{
	}
	if (index == NUMBER_OF_LIGHTING_LEVELS)
		return 0;
	written = config_write("display.lighting", config_lighting_levels[index]);
	if (!written)
		return 0;
	/* (the settings it sets, each back to following it: config_reset) */
	for (index = 0; index < (int)NUMBER_OF_LIGHTING_KNOBS; index++)
	{
		const char *name = config_lighting_knob(index);

		if (name && *name)
			written &= config_reset(name);
	}
	return written;
}

int config_override(const char *name, const char *value, const char *note)
{
	long index = config_setting_index(name);

	if (index < 0)
		return 0;
	/* (the file read first, as config_set does) */
	config_value(name, config_settings[index].type);
	pthread_mutex_lock(&config_lock);
	config_override_values[index] = config_values[index];
	config_set_from_text(&config_override_values[index], config_settings[index].type, value);
	config_override_notes[index] = note;
	config_overridden[index] = 1;
	config_change_count++;
	pthread_mutex_unlock(&config_lock);
	return 1;
}

void config_override_clear(const char *name)
{
	long index = config_setting_index(name);

	if (index < 0)
		return;
	pthread_mutex_lock(&config_lock);
	if (config_overridden[index])
	{
		config_overridden[index] = 0;
		config_override_notes[index] = NULL;
		config_change_count++;
	}
	pthread_mutex_unlock(&config_lock);
}

const char *config_override_note(const char *name)
{
	long index = config_setting_index(name);
	const char *note;

	if (index < 0)
		return NULL;
	pthread_mutex_lock(&config_lock);
	note = config_overridden[index] ? (config_override_notes[index] ? config_override_notes[index] : "") : NULL;
	pthread_mutex_unlock(&config_lock);
	return note;
}

int config_setting_retired(const char *name)
{
	long index = config_setting_index(name);

	return index >= 0 && (config_settings[index].platforms & CONFIG_PLATFORM) &&
		(config_settings[index].platforms & _platform_old) != 0;
}

#include <errno.h>
#if !defined(HALO_XBOX_CONSOLE) && !defined(HALO_XBOX360_CONSOLE)
/* ---------- the console's setting command (source/main/console.c's
CONSOLE_SETTING_COMMAND, the same gate less the dedicated server's, whose
file tools/test_port_config.py checks it refuses the game's settings in)

"setting <key>" says a setting's value, "setting <key> <value>" sets it as
config.toml would (the same words, and the [tuning] knobs held in range by
config_tuning_apply, which logs it) and writes it there, and "setting" with
nothing or the start of a key lists the settings. A network game's holds
stay: they are made where the settings are read (render.c's render_tuning,
particles.c, object_lights.c), and the command says so. */

/* what a network game holds, for the settings it holds where they could
hide or show a player (docs/settings.md, "Tuning") */
static const struct
{
	const char *name;
	const char *held;
} config_network_holds[] =
{
	{ "tuning.preset", "A network game keeps its knobs from hiding players." },
	{ "display.particle_limit", "A network game keeps at least 1024 particles." },
	{ "display.dynamic_light_limit", "A network game keeps at least 8 lights." },
	{ "display.specular_light_limit", "A network game keeps at least 2 lights with shine." },
	{ "tuning.particle_thinning", "A network game thins only past 1024 particles." },
	{ "tuning.effects", "A network game still draws the grass, rain and snow." },
	{ "tuning.object_cull_pixels", "A network game leaves out only debris." },
};

#define NUMBER_OF_NETWORK_HOLDS (sizeof(config_network_holds) / sizeof(config_network_holds[0]))

/* whether two words are the same in any case */
static int config_console_same(const char *a, const char *b)
{
	for (; *a && *b; a++, b++)
	{
		if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
			return 0;
	}
	return *a == *b;
}

/* whether a setting's value is not shown (a token or a password) */
static int config_value_hidden(const char *name)
{
	size_t length = strlen(name);

	return (length > 6 && !strcmp(name + length - 6, "_token")) ||
		((length > 9 && !strcmp(name + length - 9, "_password")) || !strcmp(name, "server.password"));
}

/* a setting's value as config.toml has it ("true", 60, "xbox" in quotes) */
static void config_console_value(const char *name, char *text, size_t size)
{
	char value[300];

	if (!config_text(name, value, sizeof(value)))
		value[0] = '\0';
	if (config_value_hidden(name) && value[0])
		snprintf(text, size, "(hidden)");
	else if (config_setting_kind(name) == CONFIG_KIND_STRING)
		snprintf(text, size, "\"%s\"", value);
	else
		snprintf(text, size, "%s", value);
}

/* a word setting's words, "a", "b" or "c" (empty for any text) */
static void config_console_words(const char *name, char *text, size_t size)
{
	size_t word_index;

	text[0] = '\0';
	for (word_index = 0; word_index < NUMBER_OF_CONFIG_WORDS; word_index++)
	{
		const char *const *words = config_words[word_index].words;
		size_t word;

		if (strcmp(config_words[word_index].name, name) || !config_words[word_index].otherwise)
			continue;
		for (word = 0; words[word]; word++)
		{
			size_t length = strlen(text);

			snprintf(text + length, size - length, "%s\"%s\"", !word ? "" : !words[word + 1] ? " or " : ", ",
				words[word]);
		}
		return;
	}
}

/* value as one of a word setting's words (in its case, an older word as
its new one: config_check_words): 1 when it is one, or the setting takes
any text */
static int config_console_word(const char *name, const char *value, char *word, size_t size)
{
	size_t word_index, old;

	snprintf(word, size, "%s", value);
	for (old = 0; old < NUMBER_OF_CONFIG_OLD_WORDS; old++)
	{
		if (!strcmp(config_old_words[old].name, name) && config_console_same(value, config_old_words[old].old_word))
		{
			snprintf(word, size, "%s", config_old_words[old].word);
			break;
		}
	}
	for (word_index = 0; word_index < NUMBER_OF_CONFIG_WORDS; word_index++)
	{
		const char *const *words = config_words[word_index].words;
		size_t index;

		if (strcmp(config_words[word_index].name, name))
			continue;
		for (index = 0; words[index]; index++)
		{
			if (config_console_same(word, words[index]))
			{
				snprintf(word, size, "%s", words[index]);
				return 1;
			}
		}
		/* (one whose reader takes other text too: display.hud_safe_zone's
		two numbers) */
		return !config_words[word_index].otherwise;
	}
	return 1;
}

void config_console_command(const char *arguments, int network_game, void (*say)(int kind, const char *text))
{
	char key[128], value[300], text[600], shown[320];
	const char *name, *end;
	size_t length;
	int index, kind, count = 0;

	while (*arguments == ' ')
		arguments++;
	for (end = arguments; *end && *end != ' '; end++)
	{
	}
	length = (size_t)(end - arguments);
	if (length >= sizeof(key))
	{
		say(CONFIG_SAY_ERROR, "setting: no setting has a name that long");
		return;
	}
	memcpy(key, arguments, length);
	key[length] = '\0';
	while (*end == ' ')
		end++;
	/* (a value in quotes, as config.toml writes one, without them) */
	snprintf(value, sizeof(value), "%s", end);
	length = strlen(value);
	while (length && value[length - 1] == ' ')
		value[--length] = '\0';
	if (length >= 2 && (value[0] == '"' || value[0] == '\'') && value[length - 1] == value[0])
	{
		memmove(value, value + 1, length - 2);
		value[length - 2] = '\0';
	}
	kind = key[0] ? config_setting_kind(key) : -1;
	if (kind < 0)
	{
		/* (none by that name: those whose names start with it) */
		for (index = 0; (name = config_setting_name(index)) != NULL; index++)
		{
			if (!name[0] || strncmp(name, key, strlen(key)))
				continue;
			config_console_value(name, shown, sizeof(shown));
			snprintf(text, sizeof(text), "%s = %s", name, shown);
			say(CONFIG_SAY_OUTPUT, text);
			count++;
		}
		if (!count)
		{
			snprintf(text, sizeof(text), "setting: no setting is named %s", key);
			say(CONFIG_SAY_ERROR, text);
			return;
		}
		snprintf(text, sizeof(text), "%d setting%s. setting <key> <value> sets one.", count, count == 1 ? "" : "s");
		say(CONFIG_SAY_NOTE, text);
		return;
	}
	if (!*end)
	{
		char fallback[300], words[200];

		config_console_value(key, shown, sizeof(shown));
		snprintf(text, sizeof(text), "%s = %s", key, shown);
		say(CONFIG_SAY_OUTPUT, text);
		config_console_words(key, words, sizeof(words));
		if (config_default(key, fallback, sizeof(fallback)) && !config_value_hidden(key))
		{
			snprintf(text, sizeof(text), "Default: %s%s%s.%s%s", kind == CONFIG_KIND_STRING ? "\"" : "", fallback,
				kind == CONFIG_KIND_STRING ? "\"" : "", words[0] ? " Takes " : "", words);
			if (words[0])
				strcat(text, ".");
			say(CONFIG_SAY_NOTE, text);
		}
		return;
	}
	switch (kind)
	{
	case CONFIG_KIND_BOOLEAN:
	{
		static const char *const yes[] = { "true", "on", "yes", "1" };
		static const char *const no[] = { "false", "off", "no", "0" };
		size_t word;
		int found = -1;

		for (word = 0; word < 4 && found < 0; word++)
		{
			if (config_console_same(value, yes[word]))
				found = 1;
			else if (config_console_same(value, no[word]))
				found = 0;
		}
		if (found < 0)
		{
			snprintf(text, sizeof(text), "setting: %s is true or false", key);
			say(CONFIG_SAY_ERROR, text);
			return;
		}
		snprintf(value, sizeof(value), "%s", found ? "true" : "false");
		break;
	}
	case CONFIG_KIND_INTEGER:
	case CONFIG_KIND_REAL:
	{
		char *after;

		errno = 0;
		if (kind == CONFIG_KIND_INTEGER)
			(void)strtol(value, &after, 10);
		else
			(void)strtod(value, &after);
		if (after == value || *after || errno)
		{
			snprintf(text, sizeof(text), "setting: %s takes %s", key,
				kind == CONFIG_KIND_INTEGER ? "a whole number" : "a number");
			say(CONFIG_SAY_ERROR, text);
			return;
		}
		break;
	}
	default:
	{
		char word[300], words[200];

		if (!config_console_word(key, value, word, sizeof(word)))
		{
			config_console_words(key, words, sizeof(words));
			snprintf(text, sizeof(text), "setting: %s takes %s", key, words);
			say(CONFIG_SAY_ERROR, text);
			return;
		}
		snprintf(value, sizeof(value), "%s", word);
		break;
	}
	}
	if (!config_write(key, value))
	{
		say(CONFIG_SAY_ERROR, "setting: config.toml could not be written (debug.txt says why)");
		return;
	}
	platform_log("settings: the console set %s = %s", key, config_value_hidden(key) ? "(hidden)" : value);
	config_console_value(key, shown, sizeof(shown));
	snprintf(text, sizeof(text), "%s = %s", key, shown);
	say(CONFIG_SAY_OUTPUT, text);
	if (network_game)
	{
		size_t hold;

		for (hold = 0; hold < NUMBER_OF_NETWORK_HOLDS; hold++)
		{
			if (!strcmp(config_network_holds[hold].name, key))
				say(CONFIG_SAY_NOTE, config_network_holds[hold].held);
		}
	}
}
#endif
