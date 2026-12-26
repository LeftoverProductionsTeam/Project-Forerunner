/* ChupathingyCE Windows x64 nightly, Project Ark compatibility.
 * https://github.com/ChupathingyCE/chupathingyce/tree/0b53ca82180a */
#ifndef FORERUNNER_ARK_COMPONENT_H
#define FORERUNNER_ARK_COMPONENT_H
#define ARK_REVISION "0b53ca82180a897d584881acdf241f2add0f3d03"
#define ARK_EXE_SHA256 "7de2c23cd9fcaebd3f1d62dd6dd1fb948345ae59ca081c75ef91b694f1cc0cbe"
#define ARK_SDL_SHA256 "1f98969319302a100931f4385e5918a0bd53ab07773040682d22e7edb54858c0"
static const struct {
	const char *title, *mode, *formats;
	const char *mcc, *disc, *console;
} ark_games[] = {
	{ "Halo 2", "halo2", "MCC or Xbox", "halo2_mcc", "halo2_xbox", "Xbox" },
	{ "Halo 3", "halo3", "MCC or Xbox 360", "halo3_mcc", "halo3_xbox360", "Xbox 360" },
	{ "Halo 3: ODST", "halo3odst", "MCC, offline alpha", 0, 0, 0 },
	{ "Shadowrun", "s", "Prototype files", 0, 0, 0 }
};
#define ARK_GAME_COUNT ((int)(sizeof(ark_games) / sizeof(ark_games[0])))
#endif
