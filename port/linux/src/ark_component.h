/* ChupathingyCE Windows x64 nightly, Project Ark compatibility.
 * https://github.com/ChupathingyCE/chupathingyce/tree/245c9bff3cee5126653f16de5f2b6330d070bbf7 */
#ifndef FORERUNNER_ARK_COMPONENT_H
#define FORERUNNER_ARK_COMPONENT_H
#include <string.h>
/* Returns the first missing or mismatched relative path, NULL on success. */
#ifdef _WIN64
const char *ark_package_problem(const char *base, int companion);
const char *ark_check_nightly(const char *base, int *legacy);
int ark_stable_present(const char *base, int verify);
int ark_companion_present(const char *base);
#endif
#define ARK_REVISION "245c9bff3cee5126653f16de5f2b6330d070bbf7"
#define ARK_LEGACY_REVISION "0b53ca82180a897d584881acdf241f2add0f3d03"
#define ARK_EXE_SHA256 "08797a0e33c3978993d28b1aa401026998ca6c014c05eb082882473497657b0e"
#define ARK_LEGACY_EXE_SHA256 "7de2c23cd9fcaebd3f1d62dd6dd1fb948345ae59ca081c75ef91b694f1cc0cbe"
#define ARK_LICENSE_SHA256 "230184f60bae2feaf244f10a8bac053c8ff33a183bcc365b4d8b876d2b7f4809"
#define ARK_NOTICES_SHA256 "fbf98ef567a7e1aa791dd15db7631f5b69b90ff3424352cdcb0750797f0d6a0c"
#define ARK_LEGACY_NOTICES_SHA256 "aedf529b404ecb1c8b686aef247f9efb58e183c52eb0839e97f6cbc972de83c8"
/* Private Win64 build for offline ODST and optional Halo 2/3 Preview.
 * Keep the official Ark package for setup and default launches.
 * Build from this base plus tools/ark-patches in order. */
#define ARK_STABLE_EXE "halo2-stable.exe"
#define ARK_STABLE_NOTICES "THIRD-PARTY-NOTICES-0.9.3a.txt"
#define ARK_STABLE_REVISION "273268a15d2ac705d204d6904a687f504f640412"
#define ARK_STABLE_SHA256 "070e322be09640c044a0fd03229e5225dbae3f44ba53b8faf1fb5f485d5a8b8e"
#define ARK_STABLE_NOTICES_SHA256 "58094b3841721fe143da79c39aa43d37fae5aacd5c3af6fc79bab5cf92f9ec03"
#define ARK_ODST_REVISION "f901146bd0d360575d3b602ae7c751ab5a0723ca"
/* Last numbered patch included in the verified executable pinned below.
 * Advance only with a qualified companion and matching notices. */
#define ARK_ODST_PATCH_LEVEL 68
#define ARK_ODST_NETWORK_STAMP 4
#define ARK_ODST_EXE "forerunner-odst.exe"
#define ARK_ODST_NOTICES_SHA256 "4958e4fee8349c7a104afaf62e1fe2560489c29229bba6c5a432fe35197339be"
#define ARK_ODST_SHA256 "83f36ae1426bc0bfe66aea252ed573f8e8058b7cb4b5acfd1103939a02c8f9e3"
#define ARK_SDL_SHA256 "1f98969319302a100931f4385e5918a0bd53ab07773040682d22e7edb54858c0"
static const struct {
	const char *title, *mode, *formats;
	const char *mcc, *disc, *console, *join_label;
} ark_games[] = {
	{ "Halo 2", "halo2", "MCC or Xbox", "halo2_mcc", "halo2_xbox", "Xbox", "JOIN HALO 2 BY IP" },
	{ "Halo 3", "halo3", "MCC or Xbox 360", "halo3_mcc", "halo3_xbox360", "Xbox 360", "JOIN HALO 3 BY IP" },
	{ "Halo 3: ODST", "halo3odst", "MCC, offline alpha", 0, 0, 0, 0 },
	{ "Shadowrun", "s", "Prototype files", 0, 0, 0, 0 }
};
/* The pinned halo2_mode.c consumes a scenario basename, never a path.
 * These are the campaign entries in the owner's MCC Halo 3 mapinfo. */
struct ark_mission { const char *id, *title; };
/* The opening and ending movies are not player starts. Keep the launcher
 * and Spark's direct mission metadata in agreement. */
static inline int ark_mission_playable(const struct ark_mission *mission)
{
	return mission && strcmp(mission->id, "005_intro") && strcmp(mission->id, "130_epilogue");
}
static inline int ark_mission_local_limit(const struct ark_mission *mission)
{
	return ark_mission_playable(mission) ? 4 : 1;
}
static const struct ark_mission ark_h3_missions[] = {
	{ "005_intro", "Arrival" }, { "010_jungle", "Sierra 117" },
	{ "020_base", "Crow's Nest" }, { "030_outskirts", "Tsavo Highway" },
	{ "040_voi", "The Storm" }, { "050_floodvoi", "Floodgate" },
	{ "070_waste", "The Ark" }, { "100_citadel", "The Covenant" },
	{ "110_hc", "Cortana" }, { "120_halo", "Halo" }, { "130_epilogue", "Epilogue" }
};
#define ARK_H3_MISSION_COUNT ((int)(sizeof(ark_h3_missions) / sizeof(ark_h3_missions[0])))
/* ChupathingyCE 0b53ca82180a h3_menu_basic.c, basic_odst_levels
 * (GPL-3.0-or-later), in MCC maps/info/halo3.campaign order. The drop
 * and epilogue (c100/c200) have no playable starts in this runtime. */
static const struct ark_mission ark_odst_missions[] = {
	{ "sc100", "Tayari Plaza" }, { "sc110", "Uplift Reserve" }, { "sc120", "Kizingo Blvd." },
	{ "sc130", "ONI Alpha Site" }, { "sc140", "NMPD HQ" }, { "sc150", "Kikowani Stn." },
	{ "l200", "Data Hive" }, { "l300", "Coastal Highway" }, { "h100", "Mombasa Streets" }
};
#define ARK_ODST_MISSION_COUNT ((int)(sizeof(ark_odst_missions) / sizeof(ark_odst_missions[0])))
/* ChupathingyCE 0b53ca82180a h3_menu_basic.c, basic_odst_arenas
 * (GPL-3.0-or-later). Keep the menu's -1 (first arena) for existing
 * consumers. Direct play uses the MCC mapinfo insertion, so the level
 * and its player starts agree even on two-arena maps (Milenko c1711e9f22). */
static const struct { const char *id, *title; int insertion, start; } ark_odst_arenas[] = {
	{ "sc100", "Crater", -1, 4 }, { "sc110", "Lost Platoon", -1, 4 }, { "sc120", "Rally Point", -1, 5 },
	{ "sc130", "Security Zone", -1, 4 }, { "sc130", "Alpha Site", 5, 5 }, { "sc140", "Windward", -1, 5 },
	{ "l200", "Chasm Ten", -1, 6 }, { "l300", "Last Exit", -1, 7 }, { "h100", "Crater (Night)", -1, 7 },
	{ "h100", "Rally (Night)", 8, 8 }
};
#define ARK_ODST_ARENA_COUNT ((int)(sizeof(ark_odst_arenas) / sizeof(ark_odst_arenas[0])))
/* Only Alpha Site needs the second arena's extra structure to be
 * distinguished from Security Zone. Keep launcher and discovery in step. */
static inline const char *const *ark_mcc_roots(int odst)
{
	static const char *const halo3[] = {
		"maps_halo3_mcc", "maps_halo3_xbox360", "maps_halo3", "assets_halo/maps_halo3_mcc",
		"assets_halo/maps_halo3_xbox360", "assets_halo/maps_halo3", "assets_halo/halo3", NULL
	};
	static const char *const rookie[] = { "maps_halo3odst", "assets_halo/maps_halo3odst", "assets_halo/halo3odst", NULL };
	return odst ? rookie : halo3;
}

static inline const char *ark_mcc_steam_maps(int odst)
{
	return odst ? "halo3odst/maps" : "halo3/maps";
}

#define ARK_ALPHA_SITE_INFO "info/sc130.mapinfo"
static inline int ark_mission_requires_companion(const struct ark_mission *mission)
{
	return mission && !strcmp(mission->id, "sc130");
}
/* Shared by launcher help, child launch and read-only Spark discovery.
 * BirchWoodGod's local campaign player rules, ChupathingyCE PR #3995. */
static inline const char *ark_campaign_selection_problem(const struct ark_mission *mission,
	const char *players, int odst, int preview, int corrected)
{
	int split = players && strcmp(players, "1");
	if (!odst && preview && !corrected)
		return "Preview is missing. Select Nightly under Halo 2 + 3 Build for solo play or restore the matching package.";
	if (odst && !corrected && ark_mission_requires_companion(mission))
		return "ONI Alpha Site requires the offline ODST companion. Restore it or choose another mission.";
	if (split)
	{
		if (players[0] < '2' || players[0] > '4' || players[1])
			return "Choose 1 to 4 MCC Campaign Players.";
		if (!odst && !preview)
			return "For Halo 3 split screen, select Preview under Halo 2 + 3 Build or set MCC Campaign Players to 1.";
		if (!corrected)
			return "Install the Ark companion for split screen or reset MCC Campaign Players to 1.";
		if (ark_mission_local_limit(mission) == 1)
			return "This cutscene is solo. Choose a playable mission or set MCC Campaign Players to 1.";
	}
	return NULL;
}
static inline int ark_alpha_site(int arena)
{
	return arena >= 0 && arena < ARK_ODST_ARENA_COUNT &&
		ark_odst_arenas[arena].start == 5 && !strcmp(ark_odst_arenas[arena].id, "sc130");
}
#ifdef _WIN64
/* NULL means the direct launch file checks passed, not that gameplay was tested. */
struct ark_mcc_inventory {
	const char *shared_problem;
	const char *selected_root;
	int nested_maps, campaign_verified;
	int level_verified;
	const char *missions[ARK_H3_MISSION_COUNT + ARK_ODST_MISSION_COUNT];
	const char *arenas[ARK_ODST_ARENA_COUNT];
};
/* Read-only Steam inventory, independent of Ark's selected installation. */
/* ChupathingyCE/ChupathingyCE h2_menu_make.c, BirchWoodGod f8265a563fad02f6bc78d92fd7433265883630d0.
   Target exact scenario IDs. Leave difficulty, saves and final admission to Halo 2. */
static const struct { const char *title, *scenario; } h2_levels[] = {
	{ "Options", NULL },
	{ "The Heretic", "00a_introduction" }, { "The Armory", "01a_tutorial" },
	{ "Cairo Station", "01b_spacestation" }, { "Outskirts", "03a_oldmombasa" },
	{ "Metropolis", "03b_newmombasa" }, { "The Arbiter", "04a_gasgiant" },
	{ "The Oracle", "04b_floodlab" }, { "Delta Halo", "05a_deltaapproach" },
	{ "Regret", "05b_deltatowers" }, { "Sacred Icon", "06a_sentinelwalls" },
	{ "Quarantine Zone", "06b_floodzone" }, { "Gravemind", "07a_highcharity" },
	{ "Uprising", "08a_deltacliffs" }, { "High Charity", "07b_forerunnership" },
	{ "The Great Journey", "08b_deltacontrol" }
};

int ark_h2_steam_scenario_matches(int level);
const char *ark_halo2_steam_problem(void);
void ark_mcc_inventory_read(const char *base, int odst, struct ark_mcc_inventory *inventory);
const char *ark_shadowrun_marker(const char *base);
#endif

/* Win64 ChupathingyCE, sdl_platform.c and bgfx_backend_order.h.
 * The two pinned Ark builds call Windows Vulkan "bgfx". They accept
 * "vulkan" only on Android. Preserve their device recovery order. */
static const struct ark_renderer {
	const char *choice, *label, *backend;
} ark_renderers[] = {
	{ "ark_default", "ARK DEFAULT", NULL },
	{ "vulkan", "VULKAN", "bgfx" },
	{ "d3d11", "DIRECT3D 11", "d3d11" },
	{ "d3d12", "DIRECT3D 12", "d3d12" },
	{ "gl", "OPENGL", "gl" },
	{ "bgfx-gl", "OPENGL (BGFX)", "bgfx-gl" }
};
#define ARK_RENDERER_COUNT ((int)(sizeof(ark_renderers) / sizeof(ark_renderers[0])))

/* Config keys and environment values common to both pinned implementations.
 * Neither profile content nor a server setting crosses the boundary. */
static const struct { const char *key, *environment; } ark_preferences[] = {
	{ "display.max_fps", "HALO_MAX_FPS" },
	{ "display.interpolation", "HALO_INTERPOLATION" },
	{ "display.high_res_text", "HALO_HIGH_RES_TEXT" },
	{ "display.high_res_hud", "HALO_HIGH_RES_HUD" },
	{ "display.anti_aliasing", "HALO_ANTI_ALIASING" },
	{ "display.anisotropic_filtering", "HALO_ANISOTROPIC_FILTERING" },
	{ "display.vrr", "HALO_VRR" },
	{ "audio.channels", "HALO_AUDIO_CHANNELS" },
	{ "audio.hrtf", "HALO_AUDIO_HRTF" },
	{ "audio.reverb", "HALO_REVERB" },
	{ "audio.doppler", "HALO_AUDIO_DOPPLER" },
	{ "audio.resampler", "HALO_AUDIO_RESAMPLING" },
	{ "audio.volume", "HALO_VOLUME" },
	{ "audio.music_volume", "HALO_MUSIC_VOLUME" },
	{ "audio.effects_volume", "HALO_EFFECTS_VOLUME" },
	{ "input.mouse_sensitivity", "HALO_MOUSE_SENSITIVITY" },
	{ "input.mouse_vertical_sensitivity", "HALO_MOUSE_VERTICAL_SENSITIVITY" },
	{ "input.gyro_aim", "HALO_GYRO_AIM" },
	{ "input.gyro_horizontal_axis", "HALO_GYRO_HORIZONTAL_AXIS" },
	{ "input.gyro_sensitivity_horizontal", "HALO_GYRO_SENSITIVITY_HORIZONTAL" },
	{ "input.gyro_sensitivity_vertical", "HALO_GYRO_SENSITIVITY_VERTICAL" },
	{ "input.gyro_invert_horizontal", "HALO_GYRO_INVERT_HORIZONTAL" },
	{ "input.gyro_invert_vertical", "HALO_GYRO_INVERT_VERTICAL" },
	{ "input.gyro_deadzone", "HALO_GYRO_DEADZONE" }
};
#define ARK_GAME_COUNT ((int)(sizeof(ark_games) / sizeof(ark_games[0])))
#endif
