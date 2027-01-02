#ifndef HALO_CONSOLE_NO_LIGHT_EFFECTS /* (a console draws no Light effects: halo_port_features.h) */
/* display.light_effects: the Light effects' level, and the parts of them each
level turns on. "auto" is "high" where the machine can draw it, "low" on an older Intel HD
part and "off" on a software renderer or the older drivers' OpenGL 3.3 path. Android draws
them with bgfx, and not with its OpenGL ES fallback (asked at run time: the
player can change the renderer); other OpenGL ES builds, the consoles and the
server never draw them. "low" keeps the projectile and muzzle-flash lights (with their walls),
"high" adds the emitters and the held weapons' glow. The parts' names are
chester's from GulchCE, where each was a setting of its own. "custom" reuses
those names and the same implementations, with independent saved choices.

The level is read again only when a setting changes (config_changes): a light
or a draw asks for its parts many times a frame. */
#include "lighting_config.h"
#include <string.h>

int config_boolean(const char *name);
const char *config_string(const char *name);
unsigned long config_changes(void);
#if defined(HALO_ANDROID)
/* (d3d8_gl.c's: whether bgfx draws) */
int halo_ml_renderer_bgfx(void);
#endif

/* the renderer draws in software or on the older drivers' OpenGL 3.3 path
(d3d8_gl.c): "auto" is off there; on an older Intel HD part it is "low" */
int xgpu_software_renderer, xgpu_weak_renderer;

enum
{
	_level_off,
	_level_low,
	_level_high,
	_level_custom,
};

static const struct
{
	const char *name;
	int level;
} parts[] = {
	{ "display.plasma_lighting", _level_low },
	{ "display.muzzle_lighting", _level_low },
	{ "display.plasma_occlusion", _level_low },
	{ "display.ammo_counter_lighting", _level_high },
	{ "display.needler_lighting", _level_high },
	{ "display.jackal_shield_lighting", _level_high },
	{ "display.covenant_shield_lighting", _level_high },
	{ "display.fuel_rod_lighting", _level_high },
	{ "display.weapon_glow", _level_high },
	{ "display.plasma_prong_lighting", _level_high },
	{ "display.vehicle_lighting", _level_high },
	{ "display.world_lighting", _level_high },
};

static unsigned int parts_enabled;

static int level_read(void)
{
#if (defined(HALO_GL_ES) && !defined(HALO_ANDROID)) || defined(HALO_CONSOLE) || defined(HALO_XBOX_CONSOLE) || \
	defined(HALO_CONSOLE_GL_LAYER) || defined(HALO_SERVER)
	return _level_off;
#else
	const char *level;

#if defined(HALO_ANDROID)
	/* (bgfx draws them; the OpenGL ES fallback doesn't) */
	if (!halo_ml_renderer_bgfx())
		return _level_off;
#endif
	level = config_string("display.light_effects");

	if (!strcmp(level, "custom"))
		return _level_custom;
	if (!strcmp(level, "high"))
		return _level_high;
	if (!strcmp(level, "low"))
		return _level_low;
	if (!strcmp(level, "off"))
		return _level_off;
	/* (auto, or a word the game doesn't know) */
	return xgpu_software_renderer ? _level_off : xgpu_weak_renderer ? _level_low : _level_high;
#endif
}

/* what the level depends on besides the settings: the renderer */
static int renderer_key(void)
{
#if defined(HALO_ANDROID)
	return xgpu_software_renderer * 2 + xgpu_weak_renderer + (halo_ml_renderer_bgfx() ? 4 : 0);
#else
	return xgpu_software_renderer * 2 + xgpu_weak_renderer;
#endif
}

int lighting_config_level(void)
{
	static unsigned long changes;
	static int ready, level, software;

	if (!ready || changes != config_changes() || software != renderer_key())
	{
		unsigned int i;
		changes = config_changes();
		software = renderer_key();
		level = level_read();
		parts_enabled = 0;
		for (i = 0; i < sizeof(parts) / sizeof(parts[0]); i++)
		{
			if (level == _level_custom ? config_boolean(parts[i].name) :
				level != _level_off && level >= parts[i].level)
				parts_enabled |= 1u << i;
		}
		ready = 1;
	}
	/* Keep the public quality range: custom can include high-level parts. */
	return level == _level_custom ? _level_high : level;
}

int lighting_config_boolean(const char *name)
{
	unsigned int i;
	lighting_config_level();

	for (i = 0; i < sizeof(parts) / sizeof(parts[0]); i++)
	{
		if (!strcmp(name, parts[i].name))
			return (parts_enabled & (1u << i)) != 0;
	}
	return config_boolean(name);
}
#endif
