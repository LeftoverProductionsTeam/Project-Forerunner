/*
SHIELD_LOOK.C

Adapted from chestahh, OpenCE 49de08666c, 5bc2e338ed, 010e37afc6 and
01b90687d6 (upstream-opence/testing 5ed6e7088d). AGPL-3.0, see LICENSE.

Enhanced uses the player's own plasma shader, with a different stand-off
and a short flare as the shield recharges. A custom shield, including one
drawn as a separate material on the hands, keeps its entire presentation.
*/

#include "cseries.h"
#include "real_math.h"
#include "bitmaps/bitmap_group.h"
#include "bitmaps/bitmaps.h"
#include "cache/cache_files.h"
#include "game/game_globals.h"
#include "game/players.h"
#include "math/periodic_functions.h"
#include "models/model_definitions.h"
#include "objects/object_definitions.h"
#include "objects/objects.h"
#include "rasterizer/rasterizer.h"
#include "rasterizer/rasterizer_model_types.h"
#include "rasterizer/xbox/rasterizer_xbox_hardware_bitmaps.h"
#include "render/render.h"
#include "render/render_sprite.h"
#include "scenario/scenario.h"
#include "shaders/shader_definitions.h"
#include "tag_files/tag_files.h"
#include "units/units.h"
#include "halo_port_limits.h"
#include "mcc_cache.h"
#include "mods.h"
#include "network_shield_effects.h"
#include "shield_look.h"

#include <stdint.h>
#include <string.h>

void platform_log(char const *format, ...);
char const *config_string(char const *name);
unsigned long config_changes(void);
boolean tag_index_is_group(long tag_index, long group_tag);

/* models.c keeps the native model shader reference private. */
struct model_shader_reference
{
	struct tag_reference shader;
	short permutation_index;
	word pad;
	long unused[3];
};
typedef char shield_model_shader_size_assert[sizeof(struct model_shader_reference) == 0x20 ? 1 : -1];

/* This port keeps CE and Xbox tag ranges in cache_files_tag_cache.
 * MCC uses a separate tag window. Check the translated host addresses. */
static boolean cache_file_tag_cache_contains(void const *address, long size)
{
	unsigned long capacity;
	uintptr_t start;

	if (!address || size <= 0)
		return FALSE;
	if (mcc_cache_tags_loaded())
		return mcc_cache_contains(address, size);
	start = (uintptr_t)cache_files_tag_cache(&capacity);
	return start && (unsigned long)size <= capacity && (uintptr_t)address >= start &&
		(uintptr_t)address - start <= capacity - (unsigned long)size;
}

/* bitmaps.c, shaders.c and the Xbox rasterizer keep these enums file-local */
enum
{
	_bitmap_type_3d = 1,
	_bitmap_format_a8y8 = 3,
	_bitmap_format_a8r8g8b8 = 11,
	_bitmap_compressed_bit = 1,
	_bitmap_palettized_bit = 2,
	_bitmap_swizzled_bit = 3,
	_bitmap_linear_bit = 4,
	_shader_type_transparent_plasma = 10,
	_shader_model_alpha_blended_decal_bit = 3,
	_shader_transparent_flag_decal_bit = 1,
	_shader_framebuffer_blend_function_add = 3
};

/* tag_schema_render.c, including the shader at the start of the plasma definition */
struct shader_transparent
{
	byte numeric_counter_limit, flags;
	short first_map_type, framebuffer_blend_function, framebuffer_fade_mode, framebuffer_fade_source, pad32;
	real lens_flare_spacing;
	struct tag_reference lens_flare;
	struct tag_block extra_layers, maps;
};

struct shader_transparent_plasma_definition
{
	struct shader shader;
	byte reserved28[4];
	short intensity_exponent_source, pad2E;
	real intensity_exponent;
	short offset_exponent_source, pad36;
	real offset_amount, offset_exponent;
	byte reserved40[0x20];
	real perpendicular_alpha;
	real_rgb_color perpendicular_color;
	real parallel_alpha;
	real_rgb_color parallel_color;
	short color_source;
	byte reserved82[0x3E];
	real primary_noise_map_animation_period;
	real_vector3d primary_noise_map_animation_direction;
	real primary_noise_map_scale;
	struct tag_reference primary_noise_map;
	byte reservedE4[0x24];
	real secondary_noise_map_animation_period;
	real_vector3d secondary_noise_map_animation_direction;
	real secondary_noise_map_scale;
	struct tag_reference secondary_noise_map;
	byte reserved12C[0x20];
};

typedef char shield_plasma_size_assert[
	sizeof(struct shader_transparent_plasma_definition) == 0x14C ? 1 : -1];

struct shield_recharge
{
	long object_index;
	real seen, full;
	boolean charging, retreating;
};

static struct shield_recharge recharges[HALO_PORT_MAXIMUM_NETWORK_PLAYERS];
static struct
{
	long definition_index, hands_index;
	boolean stock;
} shield_definitions[HALO_PORT_MAXIMUM_NETWORK_PLAYERS];
static short shield_definition_count;
static long shield_noise_index = NONE;
/* One 32-cubed ARGB volume, six mip levels, rounded to a cache sector.
 * Storage and completion flag outlive a draw and even a mod rescan. */
static struct
{
	byte pixels[((32 * 32 * 32 * 8 / 7) * 4 + 511) & ~511];
	long index, offset, size;
	boolean pending, complete, waiting;
} shield_noise_read;
static boolean enhanced;
static unsigned shield_events;

/* Log once per path and map during private gameplay checks. */
static void shield_trace(unsigned event, char const *stage)
{
	if (!(shield_events & event))
	{
		shield_events |= event;
		if (config_string("debug.network_test")[0])
			platform_log("Shield Look: %s", stage);
	}
}

#include "shield_arcs.inl"

void shield_look_reset(void)
{
	shield_arcs_dispose();
	shield_events = 0;
	shield_definition_count = 0;
	/* A queued read still owns the buffer until it signals completion.
	 * Discard the result even if the next map uses the same tag index. */
	shield_noise_read.index = NONE;
	shield_noise_index = NONE;
	memset(recharges, 0, sizeof(recharges));
}

void shield_look_update(void)
{
	static unsigned long read_at = (unsigned long)-1, scans;
	static boolean requested;
	unsigned long changes = config_changes(), current_scans;
	boolean enabled;

	if (read_at != changes)
	{
		read_at = changes;
		requested = !strcmp(config_string("display.shield_look"), "classic_with_sprinkles");
	}
	enabled = requested && network_shield_look_allowed();
	if (!enabled && !enhanced)
		return;
	current_scans = port_mods_scans();
	if (enhanced && (!enabled || scans != current_scans))
		shield_look_reset();
	scans = current_scans;
	enhanced = enabled;
}

/* ---------- the stock player shield */

static boolean shield_stock_plasma(struct shader_transparent_plasma_definition const *p)
{
	return p->shader.base.type == _shader_type_transparent_plasma &&
		p->intensity_exponent_source == _object_function_reference_b &&
		p->intensity_exponent == 1.f && p->offset_exponent_source == _object_function_reference_b &&
		p->offset_amount == .03f && p->offset_exponent == 2.f &&
		p->perpendicular_alpha == 1.f && p->parallel_alpha == 1.f && p->color_source == 0 &&
		p->perpendicular_color.red == 1.f && p->perpendicular_color.green == .545098f &&
		p->perpendicular_color.blue == .243137f && p->parallel_color.red == .0666667f &&
		p->parallel_color.green == .0666667f && p->parallel_color.blue == 1.f &&
		p->primary_noise_map_animation_period == 2.2f && p->primary_noise_map_scale == 10.f &&
		p->primary_noise_map_animation_direction.i == 2.f && p->primary_noise_map_animation_direction.j == 0.f &&
		p->primary_noise_map_animation_direction.k == -.3f &&
		p->secondary_noise_map_animation_period == 3.f && p->secondary_noise_map_scale == 6.f &&
		p->secondary_noise_map_animation_direction.i == 0.f && p->secondary_noise_map_animation_direction.j == 2.f &&
		p->secondary_noise_map_animation_direction.k == .5f &&
		p->primary_noise_map.index != NONE && p->primary_noise_map.index == p->secondary_noise_map.index;
}

/* A replacement volume can keep every shader field. Player definitions
often share the same noise map, so remember the last one verified. */
static boolean shield_stock_noise(long index)
{
	struct bitmap_group *group;
	struct bitmap_data *bitmap;
	uint32_t expected, hash = 2166136261u;
	long size, i;

	if (index == shield_noise_index && index != NONE)
		return TRUE;
	if (!tag_index_is_group(index, BITMAP_GROUP_TAG))
		return FALSE;
	group = bitmap_group_get(index);
	if (!cache_file_tag_cache_contains(group, sizeof(*group)) || group->bitmaps.count != 1 ||
		!cache_file_tag_cache_contains(xbox_pointer(group->bitmaps.address), sizeof(*bitmap)))
		return FALSE;
	bitmap = xbox_pointer(group->bitmaps.address);
	if (mod_bitmaps_contain(bitmap) || bitmap->width != 32 || bitmap->height != 32 || bitmap->depth != 32 ||
		bitmap->type != _bitmap_type_3d || bitmap->mipmap_count != 5 || bitmap->pixels_offset < 0 ||
		(bitmap->format != _bitmap_format_a8y8 && bitmap->format != _bitmap_format_a8r8g8b8) ||
		(bitmap->flags & (FLAG(_bitmap_compressed_bit) | FLAG(_bitmap_palettized_bit) | FLAG(_bitmap_linear_bit))) ||
		!bitmap_verify(bitmap, FALSE))
		return FALSE;
	if (bitmap->format == _bitmap_format_a8y8)
	{
		if (!TEST_FLAG(bitmap->flags, _bitmap_swizzled_bit))
			return FALSE;
		expected = 0xf2f70788u;
	}
	else
		expected = TEST_FLAG(bitmap->flags, _bitmap_swizzled_bit) ? 0x18ac1e94u : 0xe7f72da4u;
	size = bitmap_get_pixel_data_size(bitmap);
	if (size <= 0 || size > (long)sizeof(shield_noise_read.pixels) || bitmap->pixels_size < size)
		return FALSE;
	/* Never wait for disk I/O during a draw. Keep rendering the authored
	 * effect until the native cache has verified the stock volume. */
	if (shield_noise_read.pending)
	{
		if (!shield_noise_read.complete)
		{
			shield_noise_read.waiting = TRUE;
			return FALSE;
		}
		if (shield_noise_read.index != index || shield_noise_read.offset != bitmap->pixels_offset ||
			shield_noise_read.size != size)
			shield_noise_read.pending = FALSE;
	}
	if (!shield_noise_read.pending)
	{
		shield_noise_read.index = index;
		shield_noise_read.offset = bitmap->pixels_offset;
		shield_noise_read.size = size;
		shield_noise_read.complete = FALSE;
		if (cache_file_read(index, bitmap->pixels_offset, size, shield_noise_read.pixels,
			&shield_noise_read.complete, FALSE) == NONE)
			return FALSE;
		shield_noise_read.pending = TRUE;
		if (!shield_noise_read.complete)
		{
			shield_noise_read.waiting = TRUE;
			return FALSE;
		}
	}
	shield_noise_read.pending = FALSE;
	if (shield_noise_read.complete != TRUE)
		return FALSE;
	for (i = 0; i < size; i++)
		hash = (hash ^ shield_noise_read.pixels[i]) * 16777619u;
	if (hash != expected)
		return FALSE;
	shield_noise_index = index;
	return TRUE;
}

static boolean shield_stock_model(long model_index, boolean hands)
{
	struct model *model;
	struct model_shader_reference const *shaders;
	long i;

	if (!tag_index_is_group(model_index, MODELS_GROUP_TAG))
		return FALSE;
	model = model_definition_get(model_index);
	if (!cache_file_tag_cache_contains(model, sizeof(*model)) || model->shaders.count <= 0 ||
		model->shaders.count > MAXIMUM_SHADERS_PER_MODEL ||
		!cache_file_tag_cache_contains(xbox_pointer(model->shaders.address), model->shaders.count * sizeof(*shaders)))
		return FALSE;
	shaders = xbox_pointer(model->shaders.address);
	for (i = 0; i < model->shaders.count; i++)
	{
		long index = shaders[i].shader.index;
		struct shader *shader;
		word flags;

		if (!tag_index_is_group(index, SHADER_DEFINITION_TAG))
			return FALSE;
		shader = shader_definition_get(index);
		if (!cache_file_tag_cache_contains(shader, sizeof(*shader) + sizeof(flags)))
			return FALSE;
		/* (the body's additive generator lights have no counterpart on the hands) */
		if (!hands && tag_get_group_tag(index) == 'schi')
		{
			struct shader_transparent const *transparent = (struct shader_transparent const *)(shader + 1);

			if (!cache_file_tag_cache_contains(transparent, sizeof(*transparent)) ||
				transparent->flags != FLAG(_shader_transparent_flag_decal_bit) ||
				transparent->first_map_type ||
				transparent->framebuffer_blend_function != _shader_framebuffer_blend_function_add ||
				transparent->framebuffer_fade_mode || transparent->lens_flare.index != NONE ||
				transparent->extra_layers.count || transparent->maps.count != 1)
				return FALSE;
			continue;
		}
		/* (an alpha-blended model decal can itself be a shell) */
		memcpy(&flags, shader + 1, sizeof(flags));
		if (tag_get_group_tag(index) != 'soso' || TEST_FLAG(flags, _shader_model_alpha_blended_decal_bit))
			return FALSE;
	}
	return TRUE;
}

static boolean shield_stock_definition(long index, long hands_index,
	struct shader_transparent_plasma_definition const *plasma)
{
	struct _object_definition const *definition = &object_definition_get(index)->object;
	struct object_function_definition const *hit;
	struct object_attachment_definition const *attachment;
	long i;

	if (!cache_file_tag_cache_contains(definition, sizeof(*definition)) ||
		!tag_index_is_group(definition->modifier_shader.index, 'spla') ||
		!cache_file_tag_cache_contains(plasma, sizeof(*plasma)) || !shield_stock_plasma(plasma) ||
		definition->model.index == NONE || definition->widgets.count ||
		definition->function_modes[0] != _object_function_recent_shield_damage ||
		definition->function_modes[1] != _object_function_shield_vitality ||
		definition->function_modes[2] || definition->function_modes[3] ||
		definition->functions.count != 2 ||
		!cache_file_tag_cache_contains(xbox_pointer(definition->functions.address), 2 * sizeof(*hit)))
		return FALSE;
	hit = (struct object_function_definition const *)xbox_pointer(definition->functions.address) + 1;
	if (hit->flags || hit->function_type || hit->period != 1.f ||
		hit->scale_function_by_function_index != _object_function_reference_a ||
		hit->map_result_to_transition_function != _transition_function_very_early ||
		hit->wobble_magnitude || hit->square_wave_threshold || hit->step_count ||
		hit->sawtooth_count || hit->add_function_index || hit->scale_result_by_function_index ||
		hit->bounds_mode != _object_function_clip_to_bounds || hit->lower_bound != 0.f || hit->upper_bound != 1.f ||
		hit->turn_off_with_function_index != NONE || hit->scale_by)
		return FALSE;
	if (definition->attachments.count < 0 || definition->attachments.count > MAXIMUM_NUMBER_OF_ATTACHMENTS_PER_OBJECT ||
		(definition->attachments.count && !cache_file_tag_cache_contains(xbox_pointer(definition->attachments.address),
			definition->attachments.count * sizeof(*attachment))))
		return FALSE;
	attachment = xbox_pointer(definition->attachments.address);
	for (i = 0; i < definition->attachments.count; i++)
		if (attachment[i].type.group_tag != 'ligh')
			return FALSE;
	return shield_stock_model(definition->model.index, FALSE) && shield_stock_model(hands_index, TRUE) &&
		shield_stock_noise(plasma->primary_noise_map.index);
}

static boolean shield_stock(long definition_index,
	struct shader_transparent_plasma_definition const *plasma, long *hands_index)
{
	struct game_globals *globals = scenario_get_game_globals();
	struct game_globals_first_person_interface *first_person;
	short i;

	if (!cache_file_tag_cache_contains(globals, sizeof(*globals)) || globals->first_person_interface.count != 1 ||
		!cache_file_tag_cache_contains(xbox_pointer(globals->first_person_interface.address), sizeof(*first_person)))
		return FALSE;
	first_person = xbox_pointer(globals->first_person_interface.address);
	*hands_index = first_person->hands.index;
	if (*hands_index == NONE)
		return FALSE;
	for (i = 0; i < shield_definition_count; i++)
		if (shield_definitions[i].definition_index == definition_index &&
			shield_definitions[i].hands_index == *hands_index)
			return shield_definitions[i].stock;
	if (i == NUMBEROF(shield_definitions))
		return FALSE;
	shield_definitions[i].definition_index = definition_index;
	shield_definitions[i].hands_index = *hands_index;
	shield_noise_read.waiting = FALSE;
	shield_definitions[i].stock = shield_stock_definition(definition_index, *hands_index, plasma);
	/* A pending check is neither a match nor a permanent rejection. */
	if (!shield_noise_read.waiting)
	{
		shield_trace(shield_definitions[i].stock ? 1 : 2,
			shield_definitions[i].stock ? "stock volume verified" : "preserving authored shield");
		shield_definition_count++;
	}
	return shield_definitions[i].stock;
}

/* ---------- presentation */

static real shield_ease(real value)
{
	value = PIN(value, 0.f, 1.f);
	return value * value * (3.f - 2.f * value);
}

static real shield_recharge_fade(struct shield_recharge *state, long object_index, real now,
	real vitality, boolean charging)
{
	if (state->object_index != object_index || now < state->seen || now - state->seen > 1.f)
	{
		state->object_index = object_index;
		state->charging = state->retreating = FALSE;
	}
	state->seen = now;
	if (vitality > 0.f && vitality < 1.f && charging)
	{
		state->charging = TRUE;
		state->retreating = FALSE;
		return shield_ease(vitality / .06f);
	}
	if (vitality == 1.f)
	{
		if (state->charging)
		{
			state->charging = FALSE;
			state->retreating = TRUE;
			state->full = now;
		}
		if (state->retreating && now - state->full < .5f)
			return 1.f - shield_ease((now - state->full) * 2.f);
	}
	state->charging = state->retreating = FALSE;
	return 0.f;
}

void shield_look_apply(long object_index, long model_index, real_matrix4x3 const *nodes,
	struct render_model_effect *effect, boolean arms)
{
	struct unit_datum *unit;
	struct shader_transparent_plasma_definition *plasma;
	struct shield_recharge *state;
	long player, hands_index;
	real now, vitality, fade, hit;

	if (!enhanced || !effect->modifier_shader || !effect->modifier_animation.values || !nodes)
		return;
	unit = (struct unit_datum *)object_try_and_get(object_index);
	if (!unit || unit->object.type != _object_type_biped || unit->unit.player_index == NONE)
		return;
	player = DATUM_INDEX_TO_ABSOLUTE_INDEX(unit->unit.player_index);
	plasma = (struct shader_transparent_plasma_definition *)effect->modifier_shader;
	if (player < 0 || player >= NUMBEROF(recharges) ||
		!shield_stock(unit->definition_index, plasma, &hands_index) || (arms && hands_index != model_index))
		return;
	state = &recharges[player];
	now = global_frame_parameters.game_time_sec;
	vitality = unit->object.shield_vitality;
	if (TEST_FLAG(unit->object.damage_flags, _object_dead_bit) || unit->unit.active_camouflage > 0.f ||
		!(now >= 0.f && now < 10000000.f))
	{
		state->charging = state->retreating = FALSE;
		return;
	}
	/* The overshield supplies its own rise and intensity. Keep the body's
	closer stand-off throughout the rise and both layers. */
	if (TEST_FLAG(unit->object.damage_flags, _object_shield_over_charging_bit) || vitality > 1.f)
	{
		state->charging = state->retreating = FALSE;
		fade = 0.f;
	}
	else
	{
		fade = shield_recharge_fade(state, object_index, now, vitality,
			TEST_FLAG(unit->object.damage_flags, _object_shield_charging_bit));
		if (vitality <= 0.f && TEST_FLAG(unit->object.damage_flags, _object_shield_depleted_bit))
			shield_arcs_draw(object_index, model_index, nodes, arms ? MAXIMUM_NODES_PER_MODEL :
				unit->object.node_matrices.size / (short)sizeof(*nodes), effect->modifier_animation.values, arms, now);
	}

	hit = effect->modifier_animation.values[1];
	if (!fade && (arms || !(hit > 0.f)))
		return;
	/* (the queued draw keeps the map's textures and the original animation
	values, including the arms' identity for the field-of-view limit) */
	plasma = rasterizer_memory_alloc(plasma, sizeof(*plasma));
	if (!plasma)
		return;
	effect->modifier_shader = &plasma->shader;
	if (fade > 0.f)
	{
		real progress = shield_ease(vitality);
		real intensity = (.22f + .25f * progress) * fade * (1.f + .75f * (1.f - fade));

		/* (the hit function can be zero throughout a recharge) */
		shield_trace(arms ? 4 : 8, arms ? "hands recharge" : "body recharge");
		plasma->intensity_exponent_source = 0;
		plasma->perpendicular_alpha = plasma->parallel_alpha = MAX(hit, intensity);
		plasma->offset_exponent = 0.f;
		plasma->offset_amount = (arms ? .03f : .0125f * 1.15f) * (.3f + .7f * progress) * fade;
	}
	else
	{
		plasma->offset_amount = .0125f;
		plasma->offset_exponent = .5f;
	}
}
