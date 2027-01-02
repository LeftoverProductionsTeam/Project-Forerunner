/*
RENDER_OBJECTS.C

symbols in this file:
0017A740 00a0:
	_object_get_render_bounding_sphere (0000)
0017A7E0 0040:
	_render_objects_initialize (0000)
0017A820 0010:
	_render_objects_initialize_for_new_map (0000)
0017A830 0020:
	_render_objects_dispose_from_old_map (0000)
0017A850 0010:
	_render_objects_dispose (0000)
0017A860 0070:
	_code_0017a860 (0000)
0017A8D0 00b0:
	_code_0017a8d0 (0000)
0017A980 0060:
	_code_0017a980 (0000)
0017A9E0 0480:
	_code_0017a9e0 (0000)
0017AE60 00a0:
	_code_0017ae60 (0000)
0017AF00 00d0:
	_code_0017af00 (0000)
0017AFD0 00b0:
	_code_0017afd0 (0000)
0017B080 0100:
	_code_0017b080 (0000)
0017B180 0060:
	_code_0017b180 (0000)
0017B1E0 02d0:
	_code_0017b1e0 (0000)
0017B4B0 0320:
	_code_0017b4b0 (0000)
0017B7D0 0130:
	_code_0017b7d0 (0000)
0017B900 0050:
	_object_get_cached_render_lighting (0000)
0017B950 0270:
	_code_0017b950 (0000)
0017BBC0 0030:
	_code_0017bbc0 (0000)
0017BBF0 00c0:
	_render_objects (0000)
0017BCB0 0070:
	_render_object_shadows (0000)
0029FEB0 0016:
	??_C@_0BG@FKOKPMPP@render_object_shadows?$AA@ (0000)
0029FEC8 000f:
	??_C@_0P@LMDLJPAO@render_objects?$AA@ (0000)
0029FED8 001c:
	??_C@_0BM@HFAFBIOC@cached_object_render_states?$AA@ (0000)
0029FEF4 0027:
	??_C@_0CH@NBGGJMPB@c?3?2halo?2SOURCE?2render?2render_obj@ (0000)
0029FF1C 001c:
	??_C@_0BM@GFBNGBOK@cached?5object?5render?5states?$AA@ (0000)
0029FF38 0023:
	??_C@_0CD@FKDHABCL@MAXIMUM_RENDERED_OBJECTS?5exceede@ (0000)
0029FF5C 000c:
	??_C@_0M@EIIDIBKF@inactive?5?$CFs?$AA@ (0000)
0029FF68 0022:
	??_C@_0CC@IDEANNOJ@?$CD?$CD?$CD?5ERROR?5invalid?5modifier?5shade@ (0000)
0029FF8C 000f:
	??_C@_0P@POPICHFJ@data?9?$DOlighting?$AA@ (0000)
0029FF9C 0014:
	??_C@_0BE@MCONOJLA@parent_model_effect?$AA@ (0000)
0029FFB0 0091:
	??_C@_0JB@OHAJFPFN@state?9?$DOlighting?4point_light_indi@ (0000)
002A0044 002f:
	??_C@_0CP@MCHIMIAE@state?9?$DOdesired_lighting?4distant_@ (0000)
002A0074 0004:
	__real@4111745c (0000)
002A0078 0004:
	__real@3e428f5c (0000)
0030D588 0bf8:
	_render_shadows (0000)
004C0078 047e:
	_bss_004c0078 (0000)
	_debug_inactive_objects (047c)
*/

/* ---------- headers */

#include "cseries.h"
#include "armor.h"
#ifdef FORERUNNER_ARMOR
void platform_log(char const *format, ...);
#endif
#include "cseries/errors.h"
#include "cseries/profile.h"
#include "memory/data.h"
#include "math/real_math.h"
#include "bitmaps/bitmaps.h"
#include "render/render.h"
#include "shield_look.h"
#include "camera/camera_scripting.h"
#include "editor/editor_stubs.h"
#include "rasterizer/rasterizer.h"
#include "render/render_cameras_internal.h"
#include "render/render_debug.h"
#include "game/cheats.h"
#include "objects/objects.h"
#include "scenario/scenario.h"
#include "structures/structure_bsp_definitions.h"
#include "structures/structure_render.h"
#include "objects/object_definitions.h"
#include "objects/object_lights.h"
#include "objects/object_lights_rendering.h"
#include "objects/widgets/widgets.h"
#include "units/units.h"
#include "items/weapons.h"
#include "items/weapon_definitions.h"
#include "biped_ragdoll.h"
#ifdef HALO_PORT_RAGDOLLS
#include "ragdolls.h"
#endif
#include "models/models.h"
#include "models/model_definitions.h"
#include "shaders/shader_definitions.h"
#include "shaders/shaders.h"
#include "game/players.h"
#include "interface/first_person_weapons.h"
#include "sightjack.h" /* port (this fork): port/linux/game/sightjack.c */
#include "camera/director.h"
#if defined(HALO_GAME_BROWSER) && !defined(HALO_WEB)
#include "camera/observer.h"
#include "units/biped_definitions.h"
#endif
#include "cutscene/cinematics.h"
#include "tag_files/tag_files.h"
#include "saved games/game_state.h"
#include "rasterizer/rasterizer_console_vars.h"
#include "rasterizer/rasterizer_model_types.h"
#include "game/game_engine.h"
#include "network_coop.h"
#include "units/bipeds.h"
#include "halo_perf_log.h" /* port: console.perf_log */
#include "stubbs_mode.h" /* port: port/linux/game/stubbs_mode.c */
#include "stubbs_looks.h" /* port: port/linux/game/stubbs_looks.c */

/* ---------- constants */

enum
{
#ifndef HALO_XBOX_CONSOLE
	/* the native builds' larger render state cache (halo_port_capacity.h) */
	MAXIMUM_CACHED_OBJECT_RENDER_STATES = HALO_PORT_MAXIMUM_CACHED_OBJECT_RENDER_STATES,
#else
	MAXIMUM_CACHED_OBJECT_RENDER_STATES = 256,
#endif
	NUMBER_OF_SHADOW_VOLUME_PLANES = 6,
	MAXIMUM_OBJECT_RENDER_STATE_AGE = 1000,
	OBJECT_RENDER_STATE_LARGE_INTERVAL = 3,
	OBJECT_RENDER_STATE_SMALL_INTERVAL = 10,
};

enum
{
	_render_model_effect_type_none = 0,
	_render_model_effect_type_active_camouflage,
	_render_model_effect_type_modifier,
};

enum
{
	_render_model_shadow_bit = 1,
	_render_model_no_planar_fog_bit,
};

enum
{
	_render_planar_fog_mode_normal = 1,
};

#define OBJECT_RENDER_STATE_LARGE_PIXELS 400.f
#define OBJECT_RENDER_STATE_SMALL_PIXELS 100.f

#define OBJECT_SHADOW_MINIMUM_PIXELS 30.f
#define OBJECT_SHADOW_MINIMUM_DARKNESS 0.19f

/* port: adapted from SutlabSol/OpenCE-Faber render_objects.c,
 * d67d7922a96e9a24e16cbbe4015c3fe8abc1473f, AGPL-3.0-or-later.
 * Keep one decision per native frame/window: stereo eye passes share it. */
/* port: display.shadow_limit, the most objects' shadows a window draws a
frame (0: as the Xbox, as many as are big enough). The game fades an
object's shadow in as the object grows from 30 pixels across to 45
(render_object); past the limit the size it starts at is raised to the
size of the last shadow within it, ranked by size the frame before, and
moved there a part at a time, so that shadows fade in and out as the crowd
moves rather than appear and go. */
#define PORT_SHADOW_CANDIDATE_LIMIT 256
#define PORT_SHADOW_WINDOWS 4
/* the part of the way to the new size the threshold moves each frame */
#define PORT_SHADOW_THRESHOLD_EASE 0.15f
/* the fade's width past the threshold, a part of it (the game's own: 15
of 30) */
#define PORT_SHADOW_FADE_PART 0.5f

/* (the port's, port/linux/src/port_config.c) */
long config_integer(const char *name);
int config_boolean(const char *name);
unsigned long config_changes(void);

static struct
{
	real sizes[PORT_SHADOW_CANDIDATE_LIMIT];
	short count;
	real threshold;
	long frame;
	boolean collect;
} port_shadow_windows[PORT_SHADOW_WINDOWS];

/* Modifier shader tags are stable until the map changes. */
static unsigned char invalid_modifier_reported[(UNSIGNED_SHORT_MAX + 1) / 8];

/* render_object_shadows' start: this frame's threshold from the last
frame's shadows, and their list emptied for this one's */
static void port_shadow_limit_begin(
	void)
{
	short window = (short)PIN(render.window_index, 0, PORT_SHADOW_WINDOWS - 1);
	long limit = config_integer("display.shadow_limit");
	real target = OBJECT_SHADOW_MINIMUM_PIXELS;

	/* Repeated passes, including the other VR eye, use the first pass's
	 * threshold and do not count the same crowd twice. */
	if (port_shadow_windows[window].frame == render.frame_index)
	{
		port_shadow_windows[window].collect = FALSE;
		return;
	}
	port_shadow_windows[window].frame = render.frame_index;
	port_shadow_windows[window].collect = limit > 0;
	if (limit <= 0)
	{
		port_shadow_windows[window].threshold = OBJECT_SHADOW_MINIMUM_PIXELS;
		port_shadow_windows[window].count = 0;
		return;
	}

	if (limit > 0 && port_shadow_windows[window].count > limit)
	{
		short index, rank;
		real *sizes = port_shadow_windows[window].sizes;
		short count = port_shadow_windows[window].count;

		/* (the limit-th largest, by a partial selection) */
		for (rank = 0; rank < limit; rank++)
		{
			short largest = rank;

			for (index = (short)(rank + 1); index < count; index++)
			{
				if (sizes[index] > sizes[largest])
					largest = index;
			}
			{
				real swap = sizes[rank];

				sizes[rank] = sizes[largest];
				sizes[largest] = swap;
			}
		}
		target = MAX(sizes[limit - 1], OBJECT_SHADOW_MINIMUM_PIXELS);
	}
	if (port_shadow_windows[window].threshold < OBJECT_SHADOW_MINIMUM_PIXELS)
		port_shadow_windows[window].threshold = OBJECT_SHADOW_MINIMUM_PIXELS;
	port_shadow_windows[window].threshold +=
		(target - port_shadow_windows[window].threshold) * PORT_SHADOW_THRESHOLD_EASE;
	port_shadow_windows[window].count = 0;
}

/* the size an object's shadow starts at in this window this frame, and the
object counted for the next one's */
static real port_shadow_minimum_pixels(
	real level_of_detail_pixels)
{
	short window = (short)PIN(render.window_index, 0, PORT_SHADOW_WINDOWS - 1);

	/* (a cutscene's movie star is always big enough, and not ranked:
	object_get_level_of_detail_pixels) */
	if (level_of_detail_pixels >= REAL_MAX * 0.5f)
		return OBJECT_SHADOW_MINIMUM_PIXELS;
	if (port_shadow_windows[window].collect && port_shadow_windows[window].count < PORT_SHADOW_CANDIDATE_LIMIT)
		port_shadow_windows[window].sizes[port_shadow_windows[window].count++] = level_of_detail_pixels;
	return MAX(port_shadow_windows[window].threshold, render_tuning_shadow_pixels());
}

#define OBJECT_LIGHTING_MAXIMUM_COLOR_DELTA 0.03f
#define OBJECT_LIGHTING_MAXIMUM_SHADOW_VECTOR_DELTA 0.012f

/* ---------- macros */

#define object_render_state_get(index) \
	((struct object_render_state *)datum_get(cached_object_render_states, (index)))

/* ---------- structures */

struct object_render_data
{
	long object_index;
	struct render_lighting *lighting;
	boolean shadow;
	boolean no_planar_fog;
	boolean traced_shadow_receivers;
	byte pad;
	real_matrix4x3 shadow_matrix;
	real shadow_bounding_radius;
	long unused44;
};

struct object_render_state
{
	struct datum_header header;
	long object_index;
	long refresh_frame_index;
	long render_scene_index;
	long render_frame_index;
	struct render_lighting lighting;
	struct render_lighting desired_lighting;
	real level_of_detail_pixels;
};

struct render_object_globals
{
	short rendered_object_count;
	word pad;
	long rendered_object_indices[MAXIMUM_RENDERED_OBJECTS];
};

#ifndef HALO_64BIT
typedef char render_model_effect_size_assert[
	sizeof(struct render_model_effect) == 0x28 ? 1 : -1];
typedef char object_render_data_size_assert[
	sizeof(struct object_render_data) == 0x48 ? 1 : -1];
#endif
typedef char object_render_state_size_assert[
	sizeof(struct object_render_state) == 0x100 ? 1 : -1];
#ifndef HALO_XBOX_CONSOLE
/* the native builds render up to MAXIMUM_RENDERED_OBJECTS (objects.h) */
typedef char render_object_globals_size_assert[
	sizeof(struct render_object_globals) == 4 + MAXIMUM_RENDERED_OBJECTS * sizeof(long) ? 1 : -1];
#else
typedef char render_object_globals_size_assert[
	sizeof(struct render_object_globals) == 0x404 ? 1 : -1];
#endif

/* ---------- prototypes */

static boolean object_is_first_person_camera(
	long object_index);
static void find_rendered_objects(
	void);
static real object_get_level_of_detail_pixels(
	long object_index);
static void render_object_list(
	struct object_render_data *data,
	struct render_model_effect const *parent_model_effect,
	long object_index);
static void interpolate_real_rgb_color(
	union real_rgb_color *color,
	union real_rgb_color const *desired_color,
	real maximum_delta);
static void interpolate_real_argb_color(
	union real_argb_color *color,
	union real_argb_color const *desired_color,
	real maximum_delta);
static void interpolate_normal(
	real_vector3d *normal,
	real_vector3d const *desired_normal,
	real maximum_delta);
static boolean render_object_shadow_begin(
	struct object_render_data *data,
	real level_of_detail);
static void shadow_volume_plane_pair(
	real_vector3d const *normal,
	real_point3d const *point,
	real_plane3d *plane,
	real_plane3d *opposite_plane);
static void render_object_shadow_end(
	struct object_render_data *data);
static void object_render_state_refresh(
	long render_state_index,
	long object_index,
	real level_of_detail_pixels,
	boolean rebuild);
static long object_get_cached_render_state(
	long object_index,
	real level_of_detail_pixels);
static void render_object(
	struct object_render_data *data);
static void process_rendered_objects(
	struct object_render_data *data);

short structure_visibility_find_objects(
	long *object_indices,
	short maximum_object_count,
	long (*get_first_object_function)(long *reference_index, short cluster_index),
	long (*get_next_object_function)(long *reference_index),
	void (*get_bounding_sphere_function)(long object_index, real_point3d *center, real *radius),
	boolean (*unmarked_function)(long object_index),
	boolean (*mark_function)(long object_index));

extern boolean debug_objects;
extern short debug_rasterizer_light_count;

/* ---------- globals */

boolean render_shadows = TRUE;

static struct profile_section render_objects_section =
	{ "render_objects", NONE, TRUE };
static struct profile_section render_object_shadows_section =
	{ "render_object_shadows", NONE, TRUE };

struct data_array *cached_object_render_states;

static struct render_object_globals render_object_globals = { 0 };
static short rendered_shadow_object_count;

boolean debug_inactive_objects = FALSE;

static boolean reported_rendered_object_overflow = FALSE;

#ifdef HALO_CONSOLE_PERFORMANCE_MODE
/* port: whether performance mode keeps the transparent parts of the level's
objects (not the sky's, nor the first-person weapon's), and how far it draws
scenery nothing can touch */
boolean console_performance_object_transparents(void);
real console_performance_decoration_distance(void);
#endif

/* ---------- public code */

void render_objects_initialize(
	void)
{
	cached_object_render_states = game_state_data_new(
		"cached object render states",
		MAXIMUM_CACHED_OBJECT_RENDER_STATES,
		sizeof(struct object_render_state));
	match_assert("c:\\halo\\SOURCE\\render\\render_objects.c", 125, cached_object_render_states);

	return;
}

void render_objects_initialize_for_new_map(
	void)
{
	short window;
	/* port: no previous map's crowd/threshold or frame identity survives. */
	csmemset(port_shadow_windows, 0, sizeof(port_shadow_windows));
	csmemset(invalid_modifier_reported, 0, sizeof(invalid_modifier_reported));
	for (window = 0; window < PORT_SHADOW_WINDOWS; window++)
		port_shadow_windows[window].frame = NONE;
	data_make_valid(cached_object_render_states);

	return;
}

void render_objects_dispose_from_old_map(
	void)
{
	if (cached_object_render_states && cached_object_render_states->valid)
	{
		data_make_invalid(cached_object_render_states);
	}

	return;
}

void render_objects_dispose(
	void)
{
	cached_object_render_states = NULL;

	return;
}

struct render_lighting *object_get_cached_render_lighting(
	long object_index,
	real level_of_detail_pixels)
{
	static struct render_lighting lighting_storage;
	long render_state_index = object_get_cached_render_state(
		object_index,
		level_of_detail_pixels);

	if (render_state_index != NONE)
	{
		return &object_render_state_get(render_state_index)->lighting;
	}

	lights_prepare_for_object_static(object_index, &lighting_storage);
	lights_prepare_for_object_dynamic(object_index, &lighting_storage);

	return &lighting_storage;
}

#if defined(HALO_GAME_BROWSER) && !defined(HALO_WEB)
#ifndef HALO_SERVER
#include "network_recording.h"

static void render_review_actor(long model, real_matrix4x3 const *nodes, real_point3d const *center,
	real radius, char const *regions, real_rgb_color const *colors)
{
	struct render_lighting lighting;
	real pixels;

	if (distance_squared3d(&render.camera.position, center) <= radius * radius ||
		!render_frustum_sphere_visible(&render.frustum, center, radius))
		return;
	pixels = render_frustum_sphere_diameter_in_pixels(&render.frustum, center, radius);
	lights_distant_lighting_at_point(0, center, &lighting);
	render_model(model, pixels, nodes, regions, colors, NULL, &lighting, center, radius, NULL, NONE, NONE, 0);
}
#endif

static void render_forge_model(long model_index, real_matrix4x3 const *pose, real radius)
{
	struct model const *model;
	real pixels;
	short index;
	real_matrix4x3 nodes[MAXIMUM_NODES_PER_MODEL];
	struct render_lighting lighting;

	if (model_index == NONE || !valid_real(radius) || radius <= 0.f ||
		distance_squared3d(&render.camera.position, &pose->position) <= radius * radius ||
		!render_frustum_sphere_visible(&render.frustum, &pose->position, radius))
		return;
	model = model_definition_get(model_index);
	if (!model || model->nodes.count <= 0 || model->nodes.count > NUMBEROF(nodes))
		return;
	pixels = render_frustum_sphere_diameter_in_pixels(&render.frustum, &pose->position, radius);
	model_get_node_matrices(model, nodes, NULL, NULL, NULL);
	for (index = 0; index < model->nodes.count; index++)
		matrix4x3_multiply(pose, &nodes[index], &nodes[index]);
	lights_distant_lighting_at_point(0, &pose->position, &lighting);
	render_model(model_index, pixels, nodes, NULL, NULL, NULL, &lighting,
		&pose->position, radius, NULL, NONE, NONE, 0);
}

/* OpenCE-Forge uses the map's native Monitor biped as the editor avatar.
 * Submit the avatar and held preview without spawning simulation objects. */
static void render_forge_models(void)
{
	short local = render.local_player_index;
	long biped_index = director_forge_monitor_biped(local);
	real_matrix4x3 pose;
	real radius;
	long definition_index;

	if (!director_forge_flight_active(local))
		return;
	if (biped_index != NONE)
	{
		struct biped_definition const *biped = biped_definition_get(biped_index);
		struct observer_result const *view = observer_get_camera(local);
		matrix4x3_from_point_and_vectors(&pose, observer_get_focus_position(local),
			&view->forward, &view->up);
		render_forge_model(biped->object.model.index, &pose, biped->object.bounding_radius);
	}
	definition_index = cheats_forge_grab_preview(&pose, &radius);
	if (definition_index != NONE)
		render_forge_model(object_definition_get(definition_index)->object.model.index, &pose, radius);
}
#endif

void render_objects(
	void)
{
	struct object_render_data data;
	boolean first_person_pass = FALSE;

	profile_enter(render_objects_section);

	rasterizer_models_begin(FALSE);
	find_rendered_objects();
	HALO_PERF_COUNT(_halo_perf_objects, render_object_globals.rendered_object_count);

	data.shadow = FALSE;

	do
	{
		if (first_person_pass != rasterizer_debug_options.draw_first_person_weapon_first)
		{
			HALO2_HOOK_SUN_SHADOWS_CAST(0)
#if defined(HALO_GAME_BROWSER) && !defined(HALO_WEB)
			if (!director_machinima_reviewing(render.local_player_index) &&
				!director_forge_flight_active(render.local_player_index))
#endif
			{
					HALO2(if (!(__extension__ ({ boolean halo3_mode_active(void); boolean halo3odst_mode_active(void); halo3_mode_active() || halo3odst_mode_active(); }) && __extension__ ({ boolean h3_theater_hides_first_person_weapon(short); h3_theater_hides_first_person_weapon(render.local_player_index); /* port: a Halo 3 film's Theater view not the watched player's eyes: no first-person weapon drawn (port/linux/game/halo3/h3_theater.c) */ })))) first_person_weapon_draw();
			}
			HALO2_HOOK_SUN_SHADOWS_CAST(1)
		}
		else
		{
#ifdef HALO_CONSOLE_PERFORMANCE_MODE
			boolean transparents = rasterizer_debug_options.draw_model_transparent_geometry;

			if (!console_performance_object_transparents())
			{
				rasterizer_debug_options.draw_model_transparent_geometry = FALSE;
			}
			process_rendered_objects(&data);
			rasterizer_debug_options.draw_model_transparent_geometry = transparents;
#else
			process_rendered_objects(&data);
#endif
		}

		first_person_pass = !first_person_pass;
	}
	while (first_person_pass);
	/* port: Stubbs mode's corn (port/linux/game/stubbs_vegetation.c) */
	if (stubbs_mode_active())
		stubbs_vegetation_render();
#if defined(HALO_GAME_BROWSER) && !defined(HALO_WEB)
	render_forge_models();
#ifndef HALO_SERVER
	if (director_machinima_reviewing(render.local_player_index))
		network_recording_review_actors(render_review_actor);
#endif
#endif

	rasterizer_models_end();

	profile_exit(render_objects_section);

	return;
}

#ifdef HALO_OPENXR
#include "vr_render.h"
#endif

/* Apply one uniform transform about the biped's feet to the posed body
 * and the weapon attached to it. Frame storage keeps queued draws stable.
 * Never alter object scale, simulation nodes, seat sockets or hitboxes. */
static void avatar_scale_pose(real_matrix4x3 *copy, long count, real_point3d feet, real scale)
{
	for (long i = 0; i < count; i++)
	{
		real_vector3d offset;
		vector_from_points3d(&feet, &copy[i].position, &offset);
		point_from_line3d(&feet, &offset, scale, &copy[i].position);
		copy[i].scale *= scale;
	}
}

static real_matrix4x3 const *avatar_nodes(long index, struct object_datum const *object,
	real_matrix4x3 const *nodes)
{
	if (!nodes) return nodes;
	long body = index;
	if (object->object.type == _object_type_weapon) body = object->object.parent_object_index;
	else if (object->object.type != _object_type_biped) return nodes;
	struct biped_datum const *biped = body != NONE ? biped_try_and_get(body) : NULL;
	if (!biped || biped->unit.player_index == NONE || biped->object.parent_object_index != NONE ||
		TEST_FLAG(biped->object.damage_flags, _object_dead_bit)) return nodes;
	real scale = network_coop_avatar_scale(biped->unit.player_index);
	long count = object->object.node_matrices.size / (long)sizeof(*nodes);
	if (count <= 0 || count > MAXIMUM_NODES_PER_MODEL) return nodes;
#ifdef HALO_OPENXR
	struct vr_player_pose const *pose = network_vr_pose(body);
	if (pose && index != body && pose->weapon != index) pose = NULL;
	if (!pose && scale == 1.f) return nodes;
#else
	if (scale == 1.f) return nodes;
#endif
	real_matrix4x3 *copy = rasterizer_memory_alloc(nodes, count * sizeof(*nodes));
	if (!copy) return nodes;
	real_point3d feet = biped->object.position;
	if (scale != 1.f) avatar_scale_pose(copy, count, feet, scale);
#ifdef HALO_OPENXR
	if (pose) vr_render_avatar(pose, object_definition_get(object->definition_index)->object.model.index,
		copy, count, feet, index != body);
#endif
	return copy;
}

#ifdef HALO_GAME_BROWSER
#include "floodfection_forms.h"
#endif
/* port: port/linux/game/first_person_legs.c */
boolean first_person_legs_wanted(long object_index);
real_matrix4x3 const *first_person_legs_node_matrices(long object_index, real_matrix4x3 const *nodes, real_matrix4x3 const **sockets);
/* port: port/linux/game/shield_color.c */
real_rgb_color const *shield_color_colors(long unit_index, real_rgb_color const *colors);
/* port: port/linux/game/overshield_effect.c */
real const *overshield_effect_values(long unit_index, real const *values, boolean arms);

void render_object_shadows(
	boolean traced_receivers)
{
	profile_enter(render_object_shadows_section);

	if (render_shadows)
	{
		struct object_render_data data;

		port_shadow_limit_begin(); /* port: Faber shadow budget for this frame. */
		rasterizer_environment_shadows_begin();

		data.shadow = TRUE; HALO2({ /* port: a Halo 2 level's view casts four objects' shadows at most (h2_shadows.h) */ extern void h2_shadows_view_begin(long const *object_indices, short object_count, real (*object_pixels)(long object_index), boolean (*object_is_first_person)(long object_index)); h2_shadows_view_begin(render_object_globals.rendered_object_indices, render_object_globals.rendered_object_count, object_get_level_of_detail_pixels, object_is_first_person_camera); })
		data.traced_shadow_receivers = traced_receivers;
		process_rendered_objects(&data);

		rasterizer_environment_shadows_end();
	}

	profile_exit(render_object_shadows_section);

	return;
}

/* ---------- private code */

static boolean object_is_first_person_camera(
	long object_index)
{
	long unit_index = (local_player_get_player_index(render.local_player_index) == NONE)
		? NONE
		: player_get(local_player_get_player_index(render.local_player_index))->unit_index;

	HALO2(if (__extension__ ({ boolean halo3_mode_active(void); boolean halo3odst_mode_active(void); halo3_mode_active() || halo3odst_mode_active(); }) && __extension__ ({ boolean h3_theater_hides(long, short, long *); h3_theater_hides(object_index, render.local_player_index, &unit_index); })) return TRUE; /* port: a Halo 3 film's Theater: the eyes of the player its view is, not the local player's unless they are his (port/linux/game/halo3/h3_theater.c) */)
	long eyes = director_spectator_eyes(render.local_player_index);

	if (eyes != NONE && object_index != NONE)
	{
		struct object_datum *held = object_try_and_get(object_index);
		if (eyes == object_index || (held && held->object.parent_object_index == eyes))
			return TRUE;
	}
	return (unit_index == object_index &&
		director_get_perspective(render.local_player_index) ==
			_director_perspective_first_person) ||
		scripted_camera_object_is_first_person_camera(object_index) ||
		/* port (this fork): the player a moderator watches, from inside
		their head (port/linux/game/sightjack.c) */
		sightjack_object_hidden(object_index);
}

static short find_rendered_regional_objects(struct structure_bsp const *structure, short bsp,
	short origin_cluster, short capacity, long *indices)
{
	short clusters[MAXIMUM_CLUSTERS_PER_STRUCTURE];
	short count = 0;
	short index, candidates, visible = 0;

	if (!capacity || !structure || !structure_bsp_port_verify(structure))
		return 0;
	for (index = 0; index < structure->clusters.count; index++)
	{
		if (origin_cluster == NONE || index == origin_cluster ||
			scenario_test_pvs_in_structure(structure, origin_cluster, index))
			clusters[count++] = index;
	}
	candidates = objects_in_bsp_clusters(bsp, 0, count, clusters, capacity, indices);
	for (index = 0; index < candidates; index++)
	{
		real_point3d center;
		real radius;
		object_get_render_bounding_sphere(indices[index], &center, &radius);
		if (render_frustum_sphere_visible(&render.frustum, &center, radius))
			indices[visible++] = indices[index];
	}
	return visible;
}

static void find_rendered_foreground_objects(void)
{
	object_marker_begin();

	render_object_globals.rendered_object_count = structure_visibility_find_objects(
		render_object_globals.rendered_object_indices,
		MAXIMUM_RENDERED_OBJECTS,
		cluster_get_first_collideable_object,
		cluster_get_next_collideable_object,
		object_get_render_bounding_sphere,
		object_unmarked_function,
		object_mark_function);

	render_object_globals.rendered_object_count += structure_visibility_find_objects(
		&render_object_globals.rendered_object_indices[
			render_object_globals.rendered_object_count],
		MAXIMUM_RENDERED_OBJECTS - render_object_globals.rendered_object_count,
		cluster_get_first_noncollideable_object,
		cluster_get_next_noncollideable_object,
		object_get_render_bounding_sphere,
		object_unmarked_function,
		object_mark_function);

#ifdef HALO_PORT_RAGDOLLS
	render_object_globals.rendered_object_count += ragdolls_find_rendered(
		&render_object_globals.rendered_object_indices[render_object_globals.rendered_object_count],
		MAXIMUM_RENDERED_OBJECTS - render_object_globals.rendered_object_count,
		object_unmarked_function, object_mark_function);
#endif
	object_marker_end();
}

static void find_rendered_objects(void)
{
	short bsp = render_structure_bsp_index();
	short slot;
	if (bsp == global_structure_bsp_index_get())
		find_rendered_foreground_objects();
	else
		render_object_globals.rendered_object_count = find_rendered_regional_objects(
			render_structure_bsp(), bsp, (short)render.cluster_index, MAXIMUM_RENDERED_OBJECTS,
			render_object_globals.rendered_object_indices);

	/* port: tuning.object_cull_pixels, the objects that look smaller than
	it left out here, before they are lit or cast a shadow: never one with
	something attached (a player's weapon, a flag), the camera's own, a unit
	or a projectile, and in a network game only debris
	(render_tuning_object_type_culled).
	0, the default, keeps every one, as the Xbox */
	{
		real cull_pixels = render_tuning_object_cull_pixels();

		if (cull_pixels > 0.f)
		{
			short i, kept = 0;

			for (i = 0; i < render_object_globals.rendered_object_count; i++)
			{
				long object_index = render_object_globals.rendered_object_indices[i];
				struct object_datum *object = object_get(object_index);

				if (object->object.first_child_object_index != NONE ||
					object->object.first_widget_index != NONE ||
					!render_tuning_object_type_culled(object->object.type) ||
					object_is_first_person_camera(object_index) ||
					object_get_level_of_detail_pixels(object_index) >= cull_pixels)
				{
					render_object_globals.rendered_object_indices[kept++] = object_index;
				}
			}
			render_tuning_count(_render_tuning_objects_count,
				render_object_globals.rendered_object_count - kept);
			render_object_globals.rendered_object_count = kept;
		}
	}

	/* Only the viewport's objects cast onto that viewport's shadow receivers. */
	rendered_shadow_object_count = render_object_globals.rendered_object_count;
	for (slot = 0; slot < MAXIMUM_RENDERED_NEIGHBORS; ++slot)
	{
		short neighbor_bsp = structure_render_neighbor_bsp(slot);
		short count = render_object_globals.rendered_object_count;
		if (neighbor_bsp != NONE && count < MAXIMUM_RENDERED_OBJECTS)
			render_object_globals.rendered_object_count += find_rendered_regional_objects(
				scenario_structure_bsp_try_and_get(neighbor_bsp), neighbor_bsp, structure_render_neighbor_cluster(slot),
				MAXIMUM_RENDERED_OBJECTS - count, &render_object_globals.rendered_object_indices[count]);
	}

	if (render_object_globals.rendered_object_count > rendered_shadow_object_count && !(render.frame_index & 127))
	{
		extern char const *config_string(char const *name);
		if (*config_string("debug.network_test"))
			error(_error_silent, "neighbor models view %d bsp %d: %d local, %d neighboring",
				render.window_index, bsp, rendered_shadow_object_count,
				render_object_globals.rendered_object_count - rendered_shadow_object_count);
	}

	if (render_object_globals.rendered_object_count == MAXIMUM_RENDERED_OBJECTS &&
		!reported_rendered_object_overflow)
	{
		error(_error_silent, "MAXIMUM_RENDERED_OBJECTS exceeded.");
		reported_rendered_object_overflow = TRUE;
	}

#ifdef HALO_CONSOLE_PERFORMANCE_MODE
	/* port: scenery nothing can touch, as plants, not drawn past a distance */
	{
		real distance = console_performance_decoration_distance();

		if (distance > 0.f)
		{
			short i, kept = 0, shadow_kept = 0;

			for (i = 0; i < render_object_globals.rendered_object_count; i++)
			{
				long object_index = render_object_globals.rendered_object_indices[i];
				struct object_datum *object = object_get(object_index);

				if (!TEST_FLAG(_object_mask_scenery, object->object.type) ||
					object_definition_get(object->definition_index)->object.collision_model.index != NONE ||
					distance_squared3d(&object->object.bounding_sphere_center, &render.camera.position) <
						distance * distance)
				{
					render_object_globals.rendered_object_indices[kept++] = object_index;
					if (i < rendered_shadow_object_count)
						++shadow_kept;
				}
			}
			render_object_globals.rendered_object_count = kept;
			rendered_shadow_object_count = shadow_kept;
		}
	}
#endif

	return;
}

static real object_get_level_of_detail_pixels(
	long object_index)
{
	real_point3d center;
	real radius;

	if (cinematic_in_progress() &&
		TEST_FLAG(object_get(object_index)->object.flags, _object_movie_star_bit))
	{
		return REAL_MAX;
	}

	object_get_bounding_sphere(object_index, &center, &radius);

	return render_frustum_sphere_diameter_in_pixels(&render.frustum, &center, radius);
}

static boolean stowed_weapon_pose(struct unit_datum const *unit, long model_index,
	real_matrix4x3 const *body_nodes, enum stowed_weapon_mount mount,
	struct weapon_definition const *weapon, real_matrix4x3 const *weapon_nodes,
	byte const *weapon_permutations, boolean first_person, real_matrix4x3 *pose)
{
	boolean hip = mount == _stowed_weapon_hip;
	struct object_marker marker[2];
	struct model *model = model_definition_get(model_index);
	char const *label = weapon->weapon.label;
	boolean left_thigh = hip && !_stricmp(label, "hp");
	char const *thigh_node = left_thigh ? "bip01 l thigh" : "bip01 r thigh";
	char const *name = hip ? "weapon_hip" : "weapon_back";
	real_point3d offset = hip ? (real_point3d){0.0f, -0.041f, 0.022f} :
		(real_point3d){-0.109f, -0.10f, 0.045f};
	real_vector3d forward = hip ? (real_vector3d){0.0f, 0.0f, -1.0f} :
		(real_vector3d){0.0f, 0.8f, -0.6f};
	real_vector3d up = hip ? (real_vector3d){1.0f, 0.0f, 0.0f} :
		(real_vector3d){0.0f, 0.6f, 0.8f};
	real_matrix4x3 anchor, mount_offset, socket_inverse;
	short node;

	short count = model_get_marker_by_name(model_index, name, unit->object.region_permutations,
		NULL, NONE, body_nodes, TEST_FLAG(unit->object.flags, _object_mirrored_bit), marker, first_person ? 2 : 1);
	if (count && (!first_person || (count == 1 && valid_real_point3d(&marker[0].matrix.position))))
	{
		*pose = marker[0].matrix;
#ifdef HALO_OPENXR
		if (first_person && !vr_render_holster_position(hip, TRUE, &pose->position)) return FALSE;
#endif
		/* Pair an authored body socket with a contact marker on the weapon.
		   Body markers authored for the weapon model origin still work. */
		if (model_get_marker_by_name(weapon->object.model.index, "weapon_holster", weapon_permutations,
			NULL, NONE, weapon_nodes, FALSE, marker, 1))
		{
			matrix4x3_inverse(&marker[0].matrix, &socket_inverse);
			matrix4x3_multiply(pose, &socket_inverse, pose);
		}
		return TRUE;
	}

	/* Stock profiles use the weapon's grip (its root node) and the animated
	   body axes. Long barrels run down from the right shoulder. Wider
	   receivers and sidearms need clearance on their armor-facing side. */
	if (hip)
	{
		if (!_stricmp(label, "pp") || weapon->weapon.weapon_type == _weapon_type_plasma_pistol)
			offset.x = -0.028f;
		if (!_stricmp(label, "ne") || weapon->weapon.weapon_type == _weapon_type_needler)
			offset = (real_point3d){-0.03f, -0.079f, 0.005f};
	}
	else if (!_stricmp(label, "ar"))
	{
		/* Carry the assault rifle high, with the grip toward the spine. */
		offset = (real_point3d){-0.109f, -0.035f, 0.095f};
		forward = (real_vector3d){0.0f, 0.15f, -0.988686f};
		up = (real_vector3d){0.0f, -0.988686f, -0.15f};
	}
	else if (!_stricmp(label, "sr") || !_stricmp(label, "sg"))
	{
		offset = (real_point3d){!_stricmp(label, "sr") ? -0.125f : -0.109f, -0.105f, 0.065f};
		forward = (real_vector3d){0.0f, 0.6f, -0.8f};
		up = (real_vector3d){0.0f, 0.8f, 0.6f};
	}
	else if (!_stricmp(label, "rl"))
	{
		offset = (real_point3d){-0.138f, -0.055f, 0.015f};
	}
	else if (!_stricmp(label, "ft"))
	{
		offset = (real_point3d){-0.162f, -0.065f, 0.03f};
	}
	else if (!_stricmp(label, "pr") || weapon->weapon.weapon_type == _weapon_type_plasma_rifle)
	{
		offset = (real_point3d){-0.123f, -0.08f, 0.03f};
	}

	node = model_find_node(model_index, hip ? thigh_node : "bip01 spine1");
	if (node == NONE)
	{
		node = model_find_node(model_index, hip ? "bip01 pelvis" : "bip01 spine");
		if (hip)
			offset.y -= 0.05f;
	}
	if (left_thigh)
	{
		/* Place the human pistol along the outside of the thigh plate. */
		offset.x = 0.015f;
		offset.y = -offset.y + 0.006f;
		offset.z = -0.046f;
	}
	if (!VALID_INDEX(node, MIN(model->nodes.count, MAXIMUM_NODES_PER_MODEL)))
		return FALSE;

	/* Remove the bind rotations while retaining animated node motion. The
	   stock held path also uses the root as the grip. Cancel its model
	   transform so a non-zero weapon root doesn't shift the mount. */
	matrix4x3_multiply(&body_nodes[node], model_get_default_inverse_matrix(model, node), &anchor);
	anchor.position = body_nodes[node].position;
	matrix4x3_from_point_and_vectors(&mount_offset, &offset, &forward, &up);
	matrix4x3_multiply(&anchor, &mount_offset, pose);
#ifdef HALO_OPENXR
	/* A shoulder reach is a draw gesture, not the rifle's model origin.
	   Retain the posed spine mount for long guns in both eyes. */
	if (first_person && !vr_render_holster_position(hip, TRUE, &pose->position)) return FALSE;
#endif
	matrix4x3_inverse(&weapon_nodes[0], &socket_inverse);
	matrix4x3_multiply(pose, &socket_inverse, pose);
	return TRUE;
}

static void render_stowed_weapons(long unit_index, struct object_render_data const *data, struct unit_datum const *unit,
	long body_model, real_matrix4x3 const *body_nodes, short only_slot, struct render_model_effect const *effect)
{
	unsigned int drawn_mounts = 0;
	short slot;

	if (stubbs_mode_active() || !body_nodes || body_model == NONE || unit->unit.player_index == NONE ||
		TEST_FLAG(unit->object.damage_flags, _object_dead_bit))
		return;

#ifdef HALO_OPENXR
	struct vr_player_pose const *vr = network_vr_pose(unit_index);
#endif
	for (slot = 0; slot < MAXIMUM_WEAPONS_PER_UNIT; slot++)
	{
		long weapon_index = unit->unit.weapon_object_indices[slot];
		struct weapon_datum const *weapon;
		struct weapon_definition const *definition;
		struct model const *model;
		enum stowed_weapon_mount mount;
		real_matrix4x3 pose, nodes[MAXIMUM_NODES_PER_MODEL];
		real radius, pixels;
		short node;
		long model_index;

		boolean in_hand = FALSE;
		boolean holstered = only_slot != NONE && only_slot == slot && slot == unit->unit.current_weapon_index;
#ifdef HALO_OPENXR
		if (vr && (vr->flags & VR_STOWED) && weapon_index == vr->weapon && slot == unit->unit.current_weapon_index)
			holstered = TRUE;
#endif
		if ((only_slot != NONE && only_slot != slot) || (!holstered && slot == unit->unit.current_weapon_index) || weapon_index == NONE)
			continue;
		weapon = weapon_try_and_get(weapon_index);
		/* During a draw, drop or replicated update a slot can temporarily
		   retain an item already drawn by the normal held/world path. */
		if (!weapon || (!holstered && (weapon->object.parent_object_index != NONE ||
			TEST_FLAG(weapon->object.flags, _object_connected_to_map_bit) ||
			!TEST_FLAG(weapon->item.flags, _item_attached_to_unit_bit))) ||
			weapon->object.owner_player_index != unit->unit.player_index)
			continue;

		definition = weapon_definition_get(weapon->definition_index);
		mount = weapon_stowed_mount(definition);
		model_index = definition->object.model.index;
		if (mount == _stowed_weapon_none || model_index == NONE)
			continue;
#ifdef HALO_OPENXR
		if (only_slot == NONE && mount == _stowed_weapon_hip)
			in_hand = vr_render_other_hand(vr, weapon_index, unit->object.position, body_nodes[0].scale, &pose);
#endif
		/* A drawn sidearm and a holstered pistol can share the same mount type. */
		if (!in_hand && TEST_FLAG(drawn_mounts, mount)) continue;
		model = model_definition_get(model_index);
		if (model->nodes.count <= 0 || model->nodes.count > NUMBEROF(nodes))
			continue;
		model_get_node_matrices(model, nodes, NULL, NULL, NULL);
		if (in_hand)
		{
			real_matrix4x3 inverse;
			matrix4x3_inverse(&nodes[0], &inverse);
			matrix4x3_multiply(&pose, &inverse, &pose);
		}
		else if (!stowed_weapon_pose(unit, body_model, body_nodes, mount, definition, nodes,
			weapon->object.region_permutations, only_slot != NONE, &pose))
			continue;
		radius = weapon->object.bounding_sphere_radius * pose.scale;
		if (radius <= 0.0f)
			continue;
		pixels = render_frustum_sphere_diameter_in_pixels(&render.frustum, &pose.position, radius);
		if (!data->shadow && !render_frustum_sphere_visible(&render.frustum, &pose.position, radius))
			continue;
		for (node = 0; node < model->nodes.count; node++)
			matrix4x3_multiply(&pose, &nodes[node], &nodes[node]);
		render_model(model_index, data->shadow ? pixels * 0.3f : pixels,
			nodes, weapon->object.region_permutations, object_get_change_colors(weapon_index),
			weapon->object.outgoing_function_values, data->lighting, &pose.position, radius,
			effect, weapon_index, weapon->object.forced_shader_permutation_index,
			data->shadow ? FLAG(_render_model_shadow_bit) :
			(data->no_planar_fog ? FLAG(_render_model_no_planar_fog_bit) : 0));
		if (!in_hand) SET_FLAG(drawn_mounts, mount, TRUE);
	}
}

/* ChupathingyCE 6c06b0e7db (GPL-3.0): report the invalid modifier once.
 * Bound the lookup by the native tag slot and clear it at each map load. */
static void render_object_report_invalid_modifier(long shader_index, long object_definition_index, short type)
{
	unsigned int slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(shader_index);
	unsigned char mask = (unsigned char)(1U << (slot % 8));
	unsigned char *entry = &invalid_modifier_reported[slot / 8];

	if (*entry & mask)
		return;
	*entry |= mask;
	error(_error_silent, "### ERROR invalid modifier shader %s (type %d) on %s: drawn without it",
		tag_get_name(shader_index), type, tag_get_name(object_definition_index));
}

/* Opt-in render permutations never replace gameplay, collision or the
 * authored damaged regions. Only a local player's matching view uses them. */
static byte const *player_view_regions(long index, struct object_datum const *object, long model_index)
{
	short count;
	byte const *original = object_get_region_permutations(index, &count);
#ifdef FORERUNNER_ARMOR
	static char const *const regions[] = { "fr_helmet", "fr_shoulders", "fr_chest" };
	static char const *const styles[] = { "", "scout", "recon", "commando" };
	byte copy[MAXIMUM_REGIONS_PER_OBJECT];
	short rank, i, slot;
	struct model const *model;
	boolean changed = FALSE;
	if (!original || count != NUMBEROF(copy) || object->object.type != _object_type_biped ||
		render.local_player_index == NONE || model_index == NONE) return original;
	rank = armor_rank(render.local_player_index, ((struct unit_datum const *)object)->unit.player_index);
	if (!rank || !(armor_choice(rank, 1) || armor_choice(rank, 2) || armor_choice(rank, 3))) return original;
	model = model_definition_get(model_index);
	csmemcpy(copy, original, sizeof(copy));
	for (i = 0; i < MIN(count, model->regions.count); ++i)
	{
		struct model_region const *region = TAG_BLOCK_GET_ELEMENT(&model->regions, i, struct model_region);
		if (original[i] != 0) continue;
		for (slot = 0; slot < NUMBEROF(regions); ++slot)
		{
			short style, j;
			if (strncmp(region->name, regions[slot], sizeof(region->name))) continue;
			style = armor_choice(rank, slot + 1);
			if (!style) break;
			for (j = 1; j < MIN(128, region->permutations.count); ++j)
			{
				struct model_region_permutation const *variant = TAG_BLOCK_GET_ELEMENT(
					&region->permutations, j, struct model_region_permutation);
				if (strncmp(variant->name, styles[style], sizeof(variant->name))) continue;
				copy[i] = (byte)j;
				changed = TRUE;
				break;
			}
			break;
		}
	}
	if (changed)
	{
		byte *kept = rasterizer_memory_alloc(copy, sizeof(copy));
		if (kept) return kept;
	}
#endif
	return original;
}

/* Match ChupathingyCE's optional FFA colors (Milenko, 4defe37b3c).
 * Keep the copy with the frame for deferred transparent parts and split views.
 * Never change the biped, team identity or the network's player profile. */
static real_rgb_color const *player_view_colors(long object_index, struct object_datum const *object, long model_index)
{
	real_rgb_color const *colors = object_get_change_colors(object_index);
	static unsigned long revision = (unsigned long)-1;
	static boolean enabled;
	unsigned long current;
	long player_index;
	real_rgb_color shown[NUMBER_OF_OBJECT_CHANGE_COLORS];
	real_rgb_color *kept;

	if (!colors || object->object.type != _object_type_biped || render.local_player_index == NONE)
		return colors;
	player_index = ((struct unit_datum const *)object)->unit.player_index;
	if (player_index == NONE)
		return colors;
#ifdef FORERUNNER_ARMOR
	/* The stock cyborg armor shader uses change color C. Preserve team and faction colors. */
	short finish = armor_choice(armor_rank(render.local_player_index, player_index), 0);
	if (finish && (!game_engine_running() || !game_engine_has_teams()) && !network_coop_active())
	{
		static real_rgb_color const finishes[] = {
			{0.f,0.f,0.f}, {.22f,.32f,.15f}, {.12f,.23f,.35f}, {.38f,.17f,.08f}
		};
		csmemcpy(shown, colors, sizeof(shown));
		static boolean reported;
		shown[armor_stock_model(model_index) ? 2 : 0] = finishes[finish];
		kept = rasterizer_memory_alloc(shown, sizeof(shown));
		if (kept && !reported)
		{
			reported = TRUE;
			if (config_string("debug.network_test")[0])
				platform_log("Armor: local %d rendering finish %d", render.local_player_index, finish);
		}
		return kept ? kept : colors;
	}
#endif
	current = config_changes();
	if (revision != current)
	{
		enabled = config_boolean("display.simple_colors") != 0;
		revision = current;
	}
	if (!enabled || !game_engine_running() || game_engine_has_teams() || network_coop_active() ||
		player_index == local_player_get_player_index(render.local_player_index))
		return colors;
	csmemcpy(shown, colors, sizeof(shown));
	shown[0].red = 1.f;
	shown[0].green = shown[0].blue = 0.f;
	kept = rasterizer_memory_alloc(shown, sizeof(shown));
	return kept ? kept : colors;
}

static void render_object_list(
	struct object_render_data *data,
	struct render_model_effect const *parent_model_effect,
	long object_index)
{
#if defined(HALO_GAME_BROWSER) && !defined(HALO_WEB)
	long detached_unit = NONE;
	if (!data->shadow && !render.camera.mirrored && director_machinima_active(render.local_player_index))
	{
		long player_index = local_player_get_player_index(render.local_player_index);
		if (player_index != NONE)
			detached_unit = player_get(player_index)->unit_index;
	}
#endif
	while (object_index != NONE)
	{
		struct object_datum *object = object_get(object_index);
#if defined(HALO_GAME_BROWSER) && !defined(HALO_WEB)
		/* A detached camera can start inside its own biped. Hide the body
		 * and its attachments for this view until the camera leaves it. */
		if (object_index == detached_unit && object->object.type == _object_type_biped)
		{
			real radius = object->object.bounding_sphere_radius;
			if (distance_squared3d(&render.camera.position, &object->object.bounding_sphere_center) <= radius * radius)
			{
				object_index = object->object.next_object_index;
				continue;
			}
		}
#endif
#ifdef HALO_OPENXR
		if (object->object.type == _object_type_weapon && object->object.parent_object_index != NONE)
		{
			struct vr_player_pose const *vr = network_vr_pose(object->object.parent_object_index);
			if (vr && (vr->flags & VR_STOWED) && vr->weapon == object_index)
			{
				object_index = object->object.next_object_index;
				continue;
			}
		}
#endif
		/* port: the player's own legs, seen looking down in first person
		(port/linux/game/first_person_legs.c): its body drawn from the waist
		down, nothing it carries */
		boolean legs = !data->shadow && !render.camera.mirrored &&
			director_spectator_eyes(render.local_player_index) == NONE &&
			object_is_first_person_camera(object_index) && first_person_legs_wanted(object_index);
		real_matrix4x3 const *full_pose = avatar_nodes(object_index, object, object_get_node_matrices(object_index));
		real_matrix4x3 const *sockets = full_pose;
		real_matrix4x3 const *node_matrices = legs ?
			first_person_legs_node_matrices(object_index, full_pose, &sockets) : full_pose;
		/* port: the function values the picture shows
		(object_function_values_for_render), kept in the rasterizer's memory
		for the frame: a modifier's group, a queued transparent part and a
		child that copies this modifier read them after this block is done,
		and the overshield finds its own values by their address
		(overshield_effect.c), so they are not copied again */
		real const *shown_functions = object->object.outgoing_function_values;
		byte const *form_regions = NULL;

#if defined(HALO_PRESENTATION_RAGDOLLS) && !defined(HALO_PORT_RAGDOLLS)
		if (!legs && object->object.type == _object_type_biped &&
			TEST_FLAG(object->object.damage_flags, _object_dead_bit))
		{
			real_matrix4x3 const *ragdoll_nodes = biped_ragdoll_drawn_nodes(object_index);
			if (ragdoll_nodes)
				node_matrices = ragdoll_nodes;
		}
#endif
		if (!object_is_first_person_camera(object_index) || render.camera.mirrored || (legs && node_matrices))
		{
			struct render_model_effect model_effect;

			if (!data->shadow)
			{
				match_assert(
					"c:\\halo\\SOURCE\\render\\render_objects.c",
					390,
					parent_model_effect);

				model_effect = *parent_model_effect;

				/* a modifier effect is not inherited by an object's children */
				if (parent_model_effect->type == _render_model_effect_type_modifier)
				{
					model_effect.type = _render_model_effect_type_none;
					model_effect.modifier_shader = NULL;
					model_effect.modifier_animation.values = NULL;
					model_effect.modifier_animation.colors = NULL;
				}
				else
				{
					/* January copies the parent effect again on this path (a second block copy in
					   both the PC and Xbox builds) */
					model_effect = *parent_model_effect;
				}
			}

			/* (port: nor a melee-only Bomb game's unseen fists,
			game_engine_bomb.c) */
			if (!TEST_FLAG(object->object.flags, _object_invisible_bit)
#ifdef HALO_GAME_BROWSER
				&& !game_engine_bomb_hides_weapon(object->definition_index)
#endif
				)
			{
				struct object_definition *definition =
					object_definition_get(object->definition_index);
				real level_of_detail_pixels = object_get_level_of_detail_pixels(object_index);
				long drawn_model = definition->object.model.index;
#ifdef HALO_GAME_BROWSER
				if (!legs && object->object.type == _object_type_biped && floodfection_forms_active())
				{
					long form_model;
					real_matrix4x3 const *pose;
					byte const *regions;
					if (floodfection_forms_render(object_index, ((struct unit_datum const *)object)->unit.player_index,
						&form_model, &pose, &regions))
					{
						/* Queued parts must outlive the next player's pose evaluation. */
						real_matrix4x3 const *kept = rasterizer_memory_alloc(pose,
							model_definition_get(form_model)->nodes.count * sizeof(*pose));
						if (kept)
						{
							drawn_model = form_model;
							node_matrices = kept;
							form_regions = regions;
						}
					}
				}
#endif

				match_assert(
					"c:\\halo\\SOURCE\\render\\render_objects.c",
					415,
					data->lighting);

				if (!data->shadow)
				{
					/* port: the tick's functions, moved into this frame, so a
					charge clicks with the picture instead of once a tick */
					{
						real values[NUMBER_OF_OUTGOING_OBJECT_FUNCTIONS];
						real *kept;

						object_function_values_for_render(object_index, values);
						kept = rasterizer_memory_alloc(values, sizeof(values));
						if (kept)
							shown_functions = kept;
					}
					if (definition->object.modifier_shader.index != NONE)
					{
						model_effect.modifier_shader = shader_definition_get(
							definition->object.modifier_shader.index);
						if (shader_type_is_valid_for_modifier(
							model_effect.modifier_shader->base.type))
						{
							/* port: a local player's shield in the color
							chosen for it (port/linux/game/shield_color.c) */
							model_effect.modifier_animation.colors =
								TEST_FLAG(_object_mask_unit, object->object.type) ?
									shield_color_colors(object_index, object_get_change_colors(object_index)) :
									object_get_change_colors(object_index);
							/* port: an overshield as it rises and lasts
							(port/linux/game/overshield_effect.c) */
							model_effect.modifier_animation.values =
								TEST_FLAG(_object_mask_unit, object->object.type) ?
									overshield_effect_values(object_index, shown_functions, FALSE) :
									shown_functions;
							/* Render-only copy. The first-person body uses a cropped
							 * pose and cannot supply the full shield attachment set. */
							if (!legs && object->object.type == _object_type_biped)
								shield_look_apply(object_index, drawn_model,
									node_matrices, &model_effect, FALSE);
						}
						else
						{
							render_object_report_invalid_modifier(definition->object.modifier_shader.index,
								object->definition_index, model_effect.modifier_shader->base.type);
							model_effect.modifier_shader = NULL;
						}
					}

					if (TEST_FLAG(_object_mask_unit, object->object.type))
					{
						/* port: between the last two ticks, as the unit is
						drawn (render_interpolation.c) */
						real super_amount;
						real active_camouflage = unit_get_drawn_camouflage(object_index, &super_amount);

						if (active_camouflage > 0.f)
						{
							model_effect.type =
								_render_model_effect_type_active_camouflage;
							model_effect.source_object_index = object_index;
							model_effect.source_object_centroid =
								object->object.bounding_sphere_center;
							model_effect.intensity = active_camouflage;
							model_effect.parameter = super_amount;
						}
					}

					if (TEST_FLAG(
						definition->object.flags,
						_object_transparency_self_occludes_bit))
					{
						model_effect.type = _render_model_effect_type_modifier;
						model_effect.source_object_index = object_index;
						model_effect.source_object_centroid =
							object->object.bounding_sphere_center;
					}

					{
						struct object_header_datum *object_header =
							object_header_get(object_index);
						char name[512];
						real_point3d text_point;

						if (debug_inactive_objects &&
							object->object.parent_object_index == NONE &&
							!TEST_FLAG(object_header->flags, _object_header_active_bit) &&
							definition->object.model.index != NONE)
						{
							/* point_from_line3d(center, global_up3d, 0.2f, &text_point), expanded so this
							   object does not emit the real_math.h point_from_line3d COMDAT */
							real_point3d const *center = &object->object.bounding_sphere_center;

							text_point.x = global_up3d->i * 0.2f + center->x;
							text_point.y = global_up3d->j * 0.2f + center->y;
							text_point.z = global_up3d->k * 0.2f + center->z;

							sprintf(
								name,
								"inactive %s",
								tag_name_strip_path(tag_get_name(object->definition_index)));

							render_debug_point(
								FALSE,
								center,
								object->object.bounding_sphere_radius,
								global_real_argb_blue);
							render_debug_string_at_point(
								FALSE,
								&text_point,
								name,
								global_real_argb_blue);
						}
					}

					render_model(
						drawn_model,
						level_of_detail_pixels,
						HALO2_ELSE(__extension__ ({ real_matrix4x3 *h3_held_weapon_drawn(long, real_matrix4x3 *); h3_held_weapon_drawn(object_index, node_matrices); }), node_matrices),
						form_regions ? form_regions : player_view_regions(object_index, object, definition->object.model.index),
						form_regions ? object_get_change_colors(object_index) : player_view_colors(object_index, object, definition->object.model.index),
						shown_functions,
						data->lighting,
						&object->object.bounding_sphere_center,
						object->object.bounding_sphere_radius,
						&model_effect,
						object_index,
						object->object.forced_shader_permutation_index,
						/* port: record the legs only if the model submits a solid part */
						(data->no_planar_fog ? FLAG(_render_model_no_planar_fog_bit) : 0) |
#ifdef FORERUNNER_ARMOR
						(!form_regions && !legs && object->object.type == _object_type_biped ?
							armor_choice(armor_rank(render.local_player_index, ((struct unit_datum const *)object)->unit.player_index), 1)
								<< _render_model_helmet_shift : 0) |
#endif
						(legs ? FLAG(_render_model_first_person_legs_bit) : 0));

					if (debug_objects)
					{
						object_type_render_debug(object_index);
					}
				}
				else
				{
					render_model(
						drawn_model,
						level_of_detail_pixels * 0.3f,
						HALO2_ELSE(__extension__ ({ real_matrix4x3 *h3_held_weapon_drawn(long, real_matrix4x3 *); h3_held_weapon_drawn(object_index, node_matrices); }), node_matrices),
						form_regions ? form_regions : player_view_regions(object_index, object, definition->object.model.index),
						object_get_change_colors(object_index),
						object->object.outgoing_function_values,
						data->lighting,
						&object->object.bounding_sphere_center,
						object->object.bounding_sphere_radius,
						NULL,
						object_index,
						object->object.forced_shader_permutation_index,
						FLAG(_render_model_shadow_bit));
				}
				if (object->object.type == _object_type_biped)
				{
					struct unit_datum const *unit = (struct unit_datum const *)object;
					short only_slot = NONE;
#ifdef HALO_OPENXR
					if (legs)
						only_slot = vr_render_holster_slot(object_index, unit->unit.current_weapon_index);
#endif
					/* The leg pass flattens upper nodes. Use the intact skeleton for sockets only. */
					if (!form_regions && (!legs || only_slot != NONE))
						render_stowed_weapons(object_index, data, unit, definition->object.model.index,
							legs ? sockets : node_matrices, only_slot,
							!data->shadow && model_effect.type == _render_model_effect_type_active_camouflage ?
								&model_effect : NULL);
				}
			}

			if (!form_regions && !data->shadow && !legs && object->object.first_widget_index != NONE)
			{
				struct render_animation animation;
				real widget_functions[NUMBER_OF_OUTGOING_OBJECT_FUNCTIONS];

				/* port: the tick's functions, moved into this frame (the
				widgets read them as they are drawn, here) */
				object_function_values_for_render(object_index, widget_functions);
				animation.colors = object_get_change_colors(object_index);
				animation.values = widget_functions;
				widgets_render(object_index, data->lighting, &animation);
			}

			if (!form_regions && object->object.first_child_object_index != NONE && !legs)
			{
				render_object_list(
					data,
					data->shadow ? NULL : &model_effect,
					object->object.first_child_object_index);
			}
		}

		object_index = object->object.next_object_index;
	}

	return;
}

static void interpolate_real_rgb_color(
	union real_rgb_color *color,
	union real_rgb_color const *desired_color,
	real maximum_delta)
{
	color->red += PIN(
		desired_color->red - color->red,
		-maximum_delta,
		maximum_delta);

	color->green += PIN(
		desired_color->green - color->green,
		-maximum_delta,
		maximum_delta);

	color->blue += PIN(
		desired_color->blue - color->blue,
		-maximum_delta,
		maximum_delta);

	return;
}

static void interpolate_real_argb_color(
	union real_argb_color *color,
	union real_argb_color const *desired_color,
	real maximum_delta)
{
	color->alpha += PIN(
		desired_color->alpha - color->alpha,
		-maximum_delta,
		maximum_delta);

	color->red += PIN(
		desired_color->red - color->red,
		-maximum_delta,
		maximum_delta);

	color->green += PIN(
		desired_color->green - color->green,
		-maximum_delta,
		maximum_delta);

	color->blue += PIN(
		desired_color->blue - color->blue,
		-maximum_delta,
		maximum_delta);

	return;
}

static void interpolate_normal(
	real_vector3d *normal,
	real_vector3d const *desired_normal,
	real maximum_delta)
{
	normal->i += PIN(
		desired_normal->i - normal->i,
		-maximum_delta,
		maximum_delta);

	normal->j += PIN(
		desired_normal->j - normal->j,
		-maximum_delta,
		maximum_delta);

	normal->k += PIN(
		desired_normal->k - normal->k,
		-maximum_delta,
		maximum_delta);

	normalize3d(normal);

	return;
}

static boolean render_object_shadow_begin(
	struct object_render_data *data,
	real level_of_detail)
{
	real_point3d center;
	real radius;
	real_vector3d shadow_right;
	union real_rgb_color shadow_color;
	struct object_datum *object;
	real shadow_intensity = level_of_detail;

	object_get_bounding_sphere(data->object_index, &center, &radius);
	/* port: where this frame draws the object, between the ticks
	(render_interpolation.c), not where the tick left it: the shadow map is
	centered there and the model drawn into it as drawn, so a fast vehicle
	(a Ghost) stood up to a tick's travel off its map's center, and the map's
	edge and corner fade cut its shadow's trailing side by as much as each
	frame's blend, flickering */
	render_interpolation_object_point(data->object_index, &center);

	perpendicular3d(&data->lighting->shadow_vector, &shadow_right);
	normalize3d(&shadow_right);
	matrix4x3_from_point_and_vectors(
		&data->shadow_matrix,
		&center,
		&shadow_right,
		&data->lighting->shadow_vector);

	shadow_color = data->lighting->shadow_color;

	object = object_get(data->object_index);
	if (TEST_FLAG(_object_mask_unit, object->object.type))
	{
		real super_amount;
		real active_camouflage = unit_get_drawn_camouflage(data->object_index, &super_amount);

		if (active_camouflage > 0.f)
		{
			shadow_intensity = (1.f - active_camouflage) * level_of_detail;
		}
	}

	/* This projection attenuates the entire traced result, including
	 * bounce light. Reserve part of it as fill under moving objects. */
	if (data->traced_shadow_receivers)
		shadow_intensity *= 0.62f;

	shadow_color.red = shadow_color.red * shadow_intensity + (1.f - shadow_intensity);
	shadow_color.green = shadow_color.green * shadow_intensity + (1.f - shadow_intensity);
	shadow_color.blue = shadow_color.blue * shadow_intensity + (1.f - shadow_intensity);

	return rasterizer_environment_shadow_begin(
		data->object_index,
		&data->shadow_matrix,
		&shadow_color,
		radius,
		&data->shadow_bounding_radius);
}

static void shadow_volume_plane_pair(
	real_vector3d const *normal,
	real_point3d const *point,
	real_plane3d *plane,
	real_plane3d *opposite_plane)
{
	plane->n = *normal;
	plane->d = dot_product3d(normal, (real_vector3d const *)point);
	negate_vector3d(&plane->n, &opposite_plane->n);
	opposite_plane->d = -plane->d;

	return;
}

static void render_object_shadow_end(
	struct object_render_data *data)
{
	real_plane3d shadow_volume_planes[NUMBER_OF_SHADOW_VOLUME_PLANES];
	real_rectangle3d shadow_volume_bounds;

	shadow_volume_plane_pair(
		&data->shadow_matrix.up,
		&data->shadow_matrix.position,
		&shadow_volume_planes[0],
		&shadow_volume_planes[1]);
	shadow_volume_planes[0].d -= data->shadow_bounding_radius * 0.5f;
	shadow_volume_planes[1].d -= data->shadow_bounding_radius * 4.f;

	shadow_volume_plane_pair(
		&data->shadow_matrix.forward,
		&data->shadow_matrix.position,
		&shadow_volume_planes[2],
		&shadow_volume_planes[3]);
	shadow_volume_planes[2].d -= data->shadow_bounding_radius;
	shadow_volume_planes[3].d -= data->shadow_bounding_radius;

	shadow_volume_plane_pair(
		&data->shadow_matrix.left,
		&data->shadow_matrix.position,
		&shadow_volume_planes[4],
		&shadow_volume_planes[5]);
	shadow_volume_planes[4].d -= data->shadow_bounding_radius;
	shadow_volume_planes[5].d -= data->shadow_bounding_radius;

	shadow_volume_bounds.x1 =
		ABS(data->shadow_matrix.forward.i) + ABS(data->shadow_matrix.left.i);
	shadow_volume_bounds.x0 = -shadow_volume_bounds.x1;
	shadow_volume_bounds.y1 =
		ABS(data->shadow_matrix.forward.j) + ABS(data->shadow_matrix.left.j);
	shadow_volume_bounds.y0 = -shadow_volume_bounds.y1;
	shadow_volume_bounds.z1 =
		ABS(data->shadow_matrix.forward.k) + ABS(data->shadow_matrix.left.k);
	shadow_volume_bounds.z0 = -shadow_volume_bounds.z1;

	shadow_volume_bounds.x0 += (data->shadow_matrix.up.i <= 0.f)
		? data->shadow_matrix.up.i * 4.f
		: data->shadow_matrix.up.i * -0.5f;
	shadow_volume_bounds.x1 += (data->shadow_matrix.up.i > 0.f)
		? data->shadow_matrix.up.i * 4.f
		: data->shadow_matrix.up.i * -0.5f;
	shadow_volume_bounds.y0 += (data->shadow_matrix.up.j <= 0.f)
		? data->shadow_matrix.up.j * 4.f
		: data->shadow_matrix.up.j * -0.5f;
	shadow_volume_bounds.y1 += (data->shadow_matrix.up.j > 0.f)
		? data->shadow_matrix.up.j * 4.f
		: data->shadow_matrix.up.j * -0.5f;
	shadow_volume_bounds.z0 += data->shadow_matrix.up.k * 4.f;
	shadow_volume_bounds.z1 -= data->shadow_matrix.up.k * 0.5f;

	shadow_volume_bounds.x0 = shadow_volume_bounds.x0 * data->shadow_bounding_radius +
		data->shadow_matrix.position.x;
	shadow_volume_bounds.x1 = shadow_volume_bounds.x1 * data->shadow_bounding_radius +
		data->shadow_matrix.position.x;
	shadow_volume_bounds.y0 = shadow_volume_bounds.y0 * data->shadow_bounding_radius +
		data->shadow_matrix.position.y;
	shadow_volume_bounds.y1 = shadow_volume_bounds.y1 * data->shadow_bounding_radius +
		data->shadow_matrix.position.y;
	shadow_volume_bounds.z0 = shadow_volume_bounds.z0 * data->shadow_bounding_radius +
		data->shadow_matrix.position.z;
	shadow_volume_bounds.z1 = shadow_volume_bounds.z1 * data->shadow_bounding_radius +
		data->shadow_matrix.position.z;

	structure_render_shadow(
		&data->shadow_matrix.position,
		data->shadow_bounding_radius * 4.f,
		&shadow_volume_bounds,
		NUMBER_OF_SHADOW_VOLUME_PLANES,
		shadow_volume_planes);

	rasterizer_environment_shadow_end();

	return;
}

static void object_render_state_refresh(
	long render_state_index,
	long object_index,
	real level_of_detail_pixels,
	boolean rebuild)
{
	struct object_render_state *state = object_render_state_get(render_state_index);
	long scene_age = render.scene_index - state->render_scene_index;
	long render_age = render.frame_index - state->render_frame_index;
#ifdef HALO_PORT_FRAMES_BETWEEN_TICKS
	/* The native builds draw several frames per tick
	(port/linux/game/render_interpolation.c), and a refresh moves the lighting
	a fixed step toward its target: refresh at the intervals in ticks the
	Xbox refreshed at in frames, so lighting changes as fast as it did. */
	long refresh_age = game_time_get() - state->refresh_frame_index;
#else
	long refresh_age = render.frame_index - state->refresh_frame_index;
#endif
	boolean refresh = FALSE;

	if (refresh_age < 0 || scene_age < 0)
	{
		scene_age = 1;
		refresh_age = 1;
	}

	if (TEST_FLAG(object_get(object_index)->object.flags, _object_static_lighting_recompute_bit) ||
		/* port: and in Stubbs mode a unit's, lit where its body is
		(port/linux/game/stubbs_looks.c) */
		(stubbs_mode_active() && stubbs_looks_object_lit_at_body(object_index)))
	{
		if (level_of_detail_pixels > OBJECT_RENDER_STATE_LARGE_PIXELS)
		{
			refresh = refresh_age > 0;
		}
		else if (level_of_detail_pixels > OBJECT_RENDER_STATE_SMALL_PIXELS)
		{
			refresh = refresh_age > OBJECT_RENDER_STATE_LARGE_INTERVAL;
		}
		else
		{
			refresh = refresh_age > OBJECT_RENDER_STATE_SMALL_INTERVAL;
		}
	}

	if (refresh &&
		render_age > 1 &&
		TEST_FLAG(
			object_get(object_index)->object.flags,
			_object_static_lighting_recompute_bit))
	{
		rebuild = TRUE;
	}

	/* port: (and taken at once, not eased toward only while it moves: a
	unit's body moves by its animation, its origin standing still) */
	if (refresh && stubbs_mode_active() && stubbs_looks_object_lit_at_body(object_index))
		rebuild = TRUE;

	if (rebuild || refresh)
	{
		state->object_index = object_index;
		lights_prepare_for_object_static(object_index, &state->desired_lighting);
		state->level_of_detail_pixels = level_of_detail_pixels;
#ifdef HALO_PORT_FRAMES_BETWEEN_TICKS
		state->refresh_frame_index = game_time_get();
#else
		state->refresh_frame_index = render.frame_index;
#endif
	}

	if (rebuild || scene_age > 0)
	{
		lights_prepare_for_object_dynamic(object_index, &state->desired_lighting);
	}

	if (!rebuild && !refresh)
	{
		if (scene_age > 0)
		{
			state->lighting.point_light_count = state->desired_lighting.point_light_count;
			state->lighting.point_light_indices[0] =
				state->desired_lighting.point_light_indices[0];
			state->lighting.point_light_indices[1] =
				state->desired_lighting.point_light_indices[1];
		}
	}
	else if (!rebuild && object_light_interpolate)
	{
		real_vector3d velocity;
		struct render_lighting *lighting = &state->lighting;
		struct render_lighting *desired_lighting = &state->desired_lighting;

		match_assert(
			"c:\\halo\\SOURCE\\render\\render_objects.c",
			635,
			state->desired_lighting.distant_light_count==2);

		object_get_velocities(object_index, &velocity, NULL);
		if (velocity.i != 0.f ||
			velocity.j != 0.f ||
			velocity.k != 0.f ||
			object_try_and_get_and_verify_type(object_index, _object_mask_machine))
		{
			interpolate_real_rgb_color(
				&lighting->ambient_color,
				&desired_lighting->ambient_color,
				OBJECT_LIGHTING_MAXIMUM_COLOR_DELTA);
			interpolate_real_argb_color(
				&lighting->reflection_tint_color,
				&desired_lighting->reflection_tint_color,
				OBJECT_LIGHTING_MAXIMUM_COLOR_DELTA);
			interpolate_real_rgb_color(
				&lighting->distant_lights[0].color,
				&desired_lighting->distant_lights[0].color,
				OBJECT_LIGHTING_MAXIMUM_COLOR_DELTA);
			interpolate_normal(
				&lighting->distant_lights[0].direction,
				&desired_lighting->distant_lights[0].direction,
				OBJECT_LIGHTING_MAXIMUM_COLOR_DELTA);
			interpolate_real_rgb_color(
				&lighting->distant_lights[1].color,
				&desired_lighting->distant_lights[1].color,
				OBJECT_LIGHTING_MAXIMUM_COLOR_DELTA);
			interpolate_normal(
				&lighting->distant_lights[1].direction,
				&desired_lighting->distant_lights[1].direction,
				OBJECT_LIGHTING_MAXIMUM_COLOR_DELTA);
			interpolate_normal(
				&lighting->shadow_vector,
				&desired_lighting->shadow_vector,
				OBJECT_LIGHTING_MAXIMUM_SHADOW_VECTOR_DELTA);
			interpolate_real_rgb_color(
				&lighting->shadow_color,
				&desired_lighting->shadow_color,
				OBJECT_LIGHTING_MAXIMUM_COLOR_DELTA);
		}

		state->lighting.point_light_count = state->desired_lighting.point_light_count;
		state->lighting.point_light_indices[0] =
			state->desired_lighting.point_light_indices[0];
		state->lighting.point_light_indices[1] =
			state->desired_lighting.point_light_indices[1];
	}
	else
	{
		state->lighting = state->desired_lighting;
	}

	{
		short point_light_index;

		for (point_light_index = 0;
			point_light_index < state->lighting.point_light_count;
			point_light_index++)
		{
			match_assert(
				"c:\\halo\\SOURCE\\render\\render_objects.c",
				690,
				state->lighting.point_light_indices[point_light_index]>=0 &&
					state->lighting.point_light_indices[point_light_index]<debug_rasterizer_light_count);
		}
	}

	state->render_scene_index = render.scene_index;
	state->render_frame_index = render.frame_index;

	return;
}

static long object_get_cached_render_state(
	long object_index,
	real level_of_detail_pixels)
{
	struct object_datum *object = object_get(object_index);
	long render_state_index = NONE;

	if (object->object.cached_render_state_index != NONE &&
		object_render_state_get(object->object.cached_render_state_index)->object_index ==
			object_index)
	{
		render_state_index = object->object.cached_render_state_index;
	}

	if (render_state_index == NONE)
	{
		render_state_index = datum_new(cached_object_render_states);
		if (render_state_index == NONE)
		{
			real oldest_age = REAL_MIN;
			long index;

			for (index = data_next_index(cached_object_render_states, NONE);
				index != NONE;
				index = data_next_index(cached_object_render_states, index))
			{
				real age = (real)(render.scene_index -
					object_render_state_get(index)->render_scene_index);

				if (age < 0.f)
				{
					age = MAXIMUM_OBJECT_RENDER_STATE_AGE;
				}

				if (age > oldest_age)
				{
					oldest_age = age;
					render_state_index = index;
				}
			}
		}

		if (render_state_index != NONE)
		{
			object_render_state_refresh(
				render_state_index,
				object_index,
				level_of_detail_pixels,
				TRUE);
			object->object.cached_render_state_index = render_state_index;
		}
	}
	else
	{
		object_render_state_refresh(
			render_state_index,
			object_index,
			level_of_detail_pixels,
			FALSE);
	}

	return render_state_index;
}

static void render_object(
	struct object_render_data *data)
{
#if defined(HALO_GAME_BROWSER) && !defined(HALO_WEB) && !defined(HALO_SERVER)
	/* Their attached weapons and riders are submitted with the recorded
	 * pose, never on top of the paused game's units or their shadows. */
	if (director_machinima_reviewing(render.local_player_index) &&
		((network_recording_review_has_actors() &&
		  object_try_and_get_and_verify_type(data->object_index, _object_mask_unit)) ||
		 (network_recording_review_has_loose_weapons() &&
		  object_try_and_get_and_verify_type(data->object_index, _object_mask_weapon)) ||
		 (network_recording_review_has_projectiles() &&
		  object_try_and_get_and_verify_type(data->object_index, _object_mask_projectile))))
		return;
#endif
	if (data->shadow)
	{
		struct object_datum *object = object_get(data->object_index);

		if (!object_is_first_person_camera(data->object_index) &&
			!TEST_FLAG(object->object.flags, _object_shadowless_bit) &&
			(!TEST_FLAG(object->object.flags, _object_invisible_bit) ||
				object->object.first_child_object_index != NONE))
		{
			real level_of_detail_pixels;
			real shadow_darkness;
			real minimum_pixels;

			data->lighting = object_get_cached_render_lighting(
				data->object_index,
				object_get_level_of_detail_pixels(data->object_index));

			level_of_detail_pixels = object_get_level_of_detail_pixels(data->object_index);
			shadow_darkness = 1.f - real_rgb_color_brightness(&data->lighting->shadow_color);

			/* port: Faber's smoothly fading, render-only shadow budget. */
			minimum_pixels = shadow_darkness > OBJECT_SHADOW_MINIMUM_DARKNESS ?
				port_shadow_minimum_pixels(level_of_detail_pixels) : OBJECT_SHADOW_MINIMUM_PIXELS;
			if (level_of_detail_pixels > minimum_pixels &&
				shadow_darkness > OBJECT_SHADOW_MINIMUM_DARKNESS)
			{
				real size_fraction =
					minimum_pixels == OBJECT_SHADOW_MINIMUM_PIXELS ?
					(level_of_detail_pixels - OBJECT_SHADOW_MINIMUM_PIXELS) * 0.06666667f :
					(level_of_detail_pixels - minimum_pixels) / (minimum_pixels * PORT_SHADOW_FADE_PART);
				real darkness_fraction =
					(shadow_darkness - OBJECT_SHADOW_MINIMUM_DARKNESS) * 9.0909081f;

				size_fraction = PIN(size_fraction, 0.f, 1.f);
				darkness_fraction = PIN(darkness_fraction, 0.f, 1.f);

				if (render_object_shadow_begin(data, darkness_fraction * size_fraction))
				{
					render_object_list(data, NULL, data->object_index);
					render_object_shadow_end(data);
				}
			}
		}
	}
	else
	{
		struct object_datum *object = object_get(data->object_index);
		boolean needs_lighting;

		if (!TEST_FLAG(object->object.flags, _object_invisible_bit) ||
			object->object.first_child_object_index != NONE ||
			widgets_need_lighting(object->object.first_widget_index))
		{
			needs_lighting = TRUE;
		}
		else
		{
			needs_lighting = FALSE;
		}

		if (needs_lighting || object->object.first_widget_index != NONE)
		{
			struct object_definition *definition =
				object_definition_get(object->definition_index);

			if (needs_lighting)
			{
				data->lighting = object_get_cached_render_lighting(
					data->object_index,
					object_get_level_of_detail_pixels(data->object_index));
			}
			else
			{
				data->lighting = NULL;
			}

			if (editor_preprocess_rendered_object(data->object_index, data->lighting))
			{
				struct render_model_effect model_effect;
				int sun_casting = 0;

				model_effect.type = _render_model_effect_type_none;
				model_effect.modifier_shader = NULL;
				model_effect.modifier_animation.values = NULL;
				model_effect.modifier_animation.colors = NULL;

				data->no_planar_fog =
					render.fog.planar_mode != _render_planar_fog_mode_normal ||
					plane3d_distance_to_point(
						&render.fog.plane,
						&object->object.bounding_sphere_center) >
						definition->object.bounding_radius;

				(void)sun_casting;
				HALO2_HOOK_SUN_SHADOWS_OBJECT_BEGIN(sun_casting, data->lighting)
				render_object_list(data, &model_effect, data->object_index);
				HALO2_HOOK_SUN_SHADOWS_OBJECT_END(sun_casting)
			}
		}
	}

	return;
}

static void process_rendered_objects(
	struct object_render_data *data)
{
	short rendered_object_index;
	short rendered_count = data->shadow ? rendered_shadow_object_count : render_object_globals.rendered_object_count;
#if defined(HALO_GAME_BROWSER) && !defined(HALO_WEB)
	long parked_player = director_forge_monitor_biped(render.local_player_index) != NONE ?
		player_control_get_unit_index(render.local_player_index) : NONE;
#endif

	for (rendered_object_index = 0;
		rendered_object_index < rendered_count;
		rendered_object_index++)
	{
		data->object_index =
			render_object_globals.rendered_object_indices[rendered_object_index];
#if defined(HALO_GAME_BROWSER) && !defined(HALO_WEB)
		if (data->object_index == parked_player)
			continue;
#endif
		render_object(data);
	}

	return;
}

#ifdef HALO_HALO2
/* port (Halo 2 mode): one object drawn alone, through its own
camera, over the frame drawn so far - nothing cleared but the depth - for
Halo 2's APPEARANCE screen's turning player model (port/linux/game/halo2/
h2_menu.c h2_menu_model_render). A window of its own: the camera's
viewport and frustum; lit by lighting (the object and its children - a
held weapon - alike), else by the object's own lighting at its place */
#include <xtl.h>
#include "rasterizer/xbox/rasterizer_xbox.h"

void render_object_alone(
	long object_index,
	struct render_camera const *camera,
	struct render_lighting const *lighting)
{
	struct rasterizer_window_begin_parameters parameters;
	struct render_camera saved_camera = render.camera;
	struct render_frustum saved_frustum = render.frustum;
	real_rectangle2d frustum_bounds;
	struct render_frustum frustum;
	struct object_render_data data;

	if (object_index == NONE || !object_try_and_get(object_index))
		return;
	render_camera_build_frustum_bounds(camera, &frustum_bounds);
	render_camera_build_frustum(camera, &frustum_bounds, &frustum, TRUE);
	memset(&parameters, 0, sizeof(parameters));
	parameters.camera = *camera;
	parameters.frustum = frustum;
	parameters.rasterizer_target = 0;   /* (the primary target) */
	parameters.window_index = render.window_index;
	parameters.suppress_clear = TRUE;
	render.camera = *camera;
	render.frustum = frustum;
	rasterizer_window_begin(&parameters);
	IDirect3DDevice8_Clear(global_d3d_device, 0, NULL, D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL, 0, 1.0f, 0);
	rasterizer_models_begin(TRUE);
	memset(&data, 0, sizeof(data));
	data.shadow = FALSE;
	data.object_index = object_index;
	if (lighting)
	{
		struct render_lighting own = *lighting;
		struct render_model_effect model_effect;

		memset(&model_effect, 0, sizeof(model_effect));
		model_effect.type = _render_model_effect_type_none;
		data.lighting = &own;
		data.no_planar_fog = TRUE;
		render_object_list(&data, &model_effect, object_index);
	}
	else
		render_object(&data);
	rasterizer_models_end();
	rasterizer_window_end();
	render.camera = saved_camera;
	render.frustum = saved_frustum;
}
#endif
