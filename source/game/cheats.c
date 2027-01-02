/*
CHEATS.C

symbols in this file:
00094C50 0020:
	_cheats_initialize (0000)
00094C70 0010:
	_cheats_dispose (0000)
00094C80 0010:
	_cheats_dispose_from_old_map (0000)
00094C90 00b0:
	_cheats_update (0000)
00094D40 0090:
	_cheats_load (0000)
00094DD0 0060:
	_cheat_active_camouflage_local_player (0000)
00094E30 0060:
	_cheat_player_index (0000)
00094E90 0010:
	_cheats_initialize_for_new_map (0000)
00094EA0 00b0:
	_cheat_teleport_to_camera (0000)
00094F50 0050:
	_cheat_active_camouflage (0000)
00094FA0 0150:
	_cheat_objects (0000)
000950F0 00d0:
	_cheat_all_weapons (0000)
000951C0 0050:
	_cheat_all_powerups (0000)
00095210 0050:
	_cheat_all_vehicles (0000)
0025AC64 003b:
	??_C@_0DL@LCJIJOPI@Cannot?5execute?5cheats?5attached?5t@ (0000)
0025ACA0 0005:
	??_C@_04JNJDPIIA@?$AN?6?7?$DL?$AA@ (0000)
0025ACA8 000e:
	??_C@_0O@KAFNGCBO@d?3?2cheats?4txt?$AA@ (0000)
0025ACB8 003a:
	??_C@_0DK@OACLODJP@Camera?5is?5outside?5BSP?4?4?4?5cannot?5@ (0000)
0025ACF4 001d:
	??_C@_0BN@DPPGFJCA@c?3?2halo?2SOURCE?2game?2cheats?4c?$AA@ (0000)
0025AD14 0004:
	__real@3ec90fdb (0000)
0043D808 0c81:
	_cheat_strings (0000)
*/

/* ---------- headers */

#include "cseries.h"
#include "cseries/errors.h"
#include "cheats.h"
#include "cache/cache_files.h"
#include "camera/director.h"
#include "camera/observer.h"
#include "game/game.h" /* port: game_connection, cheat_objects */
#include "game/game_globals.h"
#include "game/players.h"
#include "network_coop.h" /* port: existing co-op appearance replication */
#include "hs/hs.h"
#include "input/input.h"
#include "interface/hud_messaging.h"
#include "interface/terminal.h"
#include "items/items.h"
#include "items/item_definitions.h"
#include "items/weapon_definitions.h"
#include "items/weapons.h" /* port: objective weapons are not Forge clones */
#include "main/console.h"
#include "math/real_math.h"
#include "objects/objects.h"
#include "physics/collisions.h"
#include "physics/collision_features.h"
#include "physics/physics.h"
#include "rasterizer/rasterizer_console_vars.h"
#include "scenario/scenario.h"
#include "scenario/scenario_definitions.h" /* port: cheats_refused_on_map */
#include "tag_files/tag_groups.h"
#include "units/units.h"
#include "map_kind.h"
#include "spv3_mode.h"

#if (defined(_WIN32) || defined(__linux__) || defined(__APPLE__)) && \
	!defined(HALO_XBOX_CONSOLE) && !defined(HALO_CONSOLE) && !defined(HALO_ANDROID) && \
	!defined(HALO_WEB) && !defined(HALO_BROWSER)
#define NATIVE_FORGE_SIDECARS
#include "forge_files.h"
#include "coop_enemies.h"
#include "cutscene/cinematics.h"
#include "networking/network_game_globals.h"
#include "networking/network_game_manager.h"
#ifdef HALO_GAME_BROWSER
#include "../../port/linux/src/delta_peer.h"
#endif
#include "../../port/linux/src/posix.h"
void platform_translate_path(char const *xbox_path, char *host_path, unsigned long host_path_size);
char const *platform_save_root(void);
#endif
#ifdef HALO_64BIT
#include "cseries/errors.h"
#endif

/* ---------- constants */

enum
{
	MAXIMUM_CHEATS = NUMBER_OF_GAMEPAD_BUTTONS,
	MAXIMUM_CHEAT_LENGTH = 200
};

#define CHEATS_FILENAME "d:\\cheats.txt"

/* ---------- macros */

#define TAG_BLOCK_TRY_AND_GET_ELEMENT(block_address, index, type) \
	((block_address)->count ? TAG_BLOCK_GET_ELEMENT((block_address), (index), type) : NULL)

/* ---------- structures */

/* ---------- prototypes */

/* ---------- globals */

static char cheat_strings[MAXIMUM_CHEATS][MAXIMUM_CHEAT_LENGTH] = {0};
/* January emits this otherwise unreferenced byte after cheat_strings.
 * Its original name and purpose are unknown; the name is descriptive only. */
static boolean cheats_unused_flag = FALSE;

/* ---------- code */

void cheats_initialize(
	void)
{
	csmemset(cheat_strings, 0, sizeof(cheat_strings));

	return;
}

void cheats_dispose(
	void)
{
	return;
}

static long forge_selection = NONE;
static long forge_pending_definition = NONE;
static real forge_catalog_grid;
static real_point3d forge_preview_position;
static boolean forge_preview_clear;
static long forge_last_copy = NONE;
static boolean forge_cleared_by_edit;
static long forge_copies[MAXIMUM_OBJECTS_PER_MAP];

/* Host-only. Ordinary simulation movement is not an edit. Pair the revision
 * with the full datum handle so slot reuse cannot revive an old selection. */
static unsigned int forge_edit_revisions[MAXIMUM_OBJECTS_PER_MAP];

unsigned int cheats_forge_edit_revision(long object_index)
{
	long slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index);
	return VALID_INDEX(slot, NUMBEROF(forge_edit_revisions)) ? forge_edit_revisions[slot] : 0;
}

enum { FORGE_SIDECAR_OBJECTS = 128 };
#ifdef NATIVE_FORGE_SIDECARS
enum { FORGE_SIDECAR_BYTES = FORGE_SIDECAR_OBJECTS * 512 + 512 };

struct forge_fixed_pose
{
	long object_index;
	real_point3d position;
	real_vector3d forward, up;
};

static struct forge_fixed_pose forge_fixed_poses[FORGE_SIDECAR_OBJECTS];
static short forge_fixed_count;
static boolean forge_remote_physics_active;
static void forge_live_update(void);
static unsigned int forge_live_revision;
static unsigned int forge_live_edit_revision;
static unsigned int forge_live_last_request;
static boolean forge_live_has_request;
static long forge_live_handle = NONE;
static real_point3d forge_live_position;
static real_vector3d forge_live_forward, forge_live_up;
static char forge_live_token[33];
static char forge_live_campaign_name[32];

static struct
{
	char title[FORGE_FILE_TITLE_SIZE];
	char author[FORGE_FILE_AUTHOR_SIZE];
	char description[FORGE_FILE_DESCRIPTION_SIZE];
	char date[FORGE_FILE_DATE_SIZE];
	boolean owns_save, credit_unavailable, author_present;
} forge_hmv_metadata;

/* Track the last successful read or write independently for each slot.
 * The OpenCE parser modifies its input, so fingerprint before parsing. */
struct forge_slot_version
{
	int size;
	unsigned int crc;
};
static struct forge_slot_version forge_hmv_version, forge_sidecar_version;

static struct forge_slot_version forge_slot_fingerprint(void const *data, int size)
{
	struct forge_slot_version version;
	version.size = size;
	version.crc = size ? forge_file_crc32(0, (unsigned char const *)data, size) : 0;
	return version;
}

static boolean forge_slot_changed(struct forge_slot_version known, struct forge_slot_version current)
{
	return known.size && (known.size != current.size || known.crc != current.crc);
}
#endif

struct forge_move_snapshot
{
	long object_index;
	short bsp_index;
#ifdef NATIVE_FORGE_SIDECARS
	enum forge_physics_mode physics;
#endif
	real_point3d position, center;
	real_vector3d forward, up;
	real radius, scale;
	real_matrix4x3 vehicle_pose;
};

/* One ordered host history for local, guest and LiveLink edits. The
 * cursor points to the first redo, so refused restores consume no step. */
static struct forge_move_snapshot forge_last_move;
static struct forge_edit
{
	struct forge_move_snapshot before, after;
} forge_history[32];
static short forge_cursor, forge_count;

static void forge_record_edit(struct forge_move_snapshot const *destination)
{
	if (forge_cursor == NUMBEROF(forge_history))
	{
		forge_cursor--;
		memmove(forge_history, forge_history + 1, forge_cursor * sizeof(*forge_history));
	}
	forge_history[forge_cursor].before = forge_last_move;
	forge_history[forge_cursor++].after = *destination;
	forge_count = forge_cursor;
}

static void forge_forget_edits(long object_index)
{
	short read, write = 0, cursor = forge_cursor;
	for (read = 0; read < forge_count; read++)
	{
		if (forge_history[read].before.object_index == object_index)
		{
			if (read < cursor) forge_cursor--;
			continue;
		}
		if (write != read) forge_history[write] = forge_history[read];
		write++;
	}
	forge_count = write;
}

short cheats_forge_history_count(boolean redo)
{
	return redo ? forge_count - forge_cursor : forge_cursor;
}

void cheats_forge_reset(void)
{
#if defined(HALO_GAME_BROWSER) && !defined(HALO_WEB)
	cheats_forge_grab_cancel();
#endif
	forge_pending_definition = NONE;
	forge_catalog_grid = 0.f;
	forge_selection = NONE;
	forge_last_copy = NONE;
	forge_cleared_by_edit = FALSE;
	forge_cursor = forge_count = 0;
	memset(forge_copies, 0xff, sizeof(forge_copies));
	memset(forge_edit_revisions, 0, sizeof(forge_edit_revisions));
#ifdef NATIVE_FORGE_SIDECARS
	forge_fixed_count = 0;
	forge_remote_physics_active = FALSE;
	forge_live_handle = NONE;
	forge_live_has_request = FALSE;
	forge_live_revision++;
	forge_hmv_version = forge_sidecar_version = forge_slot_fingerprint(NULL, 0);
	memset(&forge_hmv_metadata, 0, sizeof(forge_hmv_metadata));
#endif
}

static void cheats_restore_client_rider_ejection(void);

void cheats_dispose_from_old_map(
	void)
{
	cheats_restore_client_rider_ejection();
	cheats_forge_reset();
}

/* network_game_globals.c's */
boolean network_game_distributed_client(void);
boolean network_game_host_cheats_refused(void);
/* bipeds.c's, player_control.c's */
extern boolean rider_ejection;
extern boolean player_autoaim_flag;
extern boolean player_magnetism_flag;
/* game_time.c's */
boolean game_time_reset_speed(void);
/* network_game_globals.c's, port_config.c's, delta_peer_game.c's */
#ifndef NATIVE_FORGE_SIDECARS
struct network_game_server *global_network_game_server_get(void);
#endif
long config_integer(const char *name);
#ifdef HALO_GAME_BROWSER
int delta_peer_game_hosting_xbox(void);
#endif

/* port: the objects a network game's host made from its console (its
cheats, its object_create), this game: past network.host_console_objects
(32 unless set; 8 while an original Xbox machine plays, whose object array
is the PC's eighth) the next is refused, and none is kept at an index past
the Xbox's own half (1,024: one there takes the place of the console's own
objects, port/linux/game/network_objects.c). A map's own scripts are not
counted: the objects they make by name are the map's, one each at most */
enum
{
	CONSOLE_OBJECTS_DEFAULT = 32,
	CONSOLE_OBJECTS_WITH_XBOX = 8,
	CONSOLE_OBJECTS_XBOX_INDEX_LIMIT = 1024
};

static long cheats_console_objects_made = 0;
static boolean cheats_console_objects_refusal_logged = FALSE;

/* whether the quota counts this object: the host of a network game, a
command typed or a cheat button's (terminal_command_running) */
static boolean cheats_console_objects_counted(
	void)
{
	return terminal_command_running && global_network_game_server_get() != NULL &&
		!network_game_distributed_client();
}

static boolean cheats_console_objects_xbox(
	void)
{
#ifdef HALO_GAME_BROWSER
	return delta_peer_game_hosting_xbox() != 0;
#else
	return FALSE;
#endif
}

static void cheats_console_objects_refused(
	char const *why)
{
	if (!cheats_console_objects_refusal_logged)
	{
		error(_error_log, "the host's console: objects refused (%s; %ld made this game)", why,
			cheats_console_objects_made);
		cheats_console_objects_refusal_logged = TRUE;
	}
	console_warning("no more objects from the console this game (%s)", why);
}

static long cheats_console_objects_limit(void)
{
	long limit = config_integer("network.host_console_objects");
	if (limit < 0)
		limit = CONSOLE_OBJECTS_DEFAULT;
	if (limit > 0 && cheats_console_objects_xbox() && limit > CONSOLE_OBJECTS_WITH_XBOX)
		limit = CONSOLE_OBJECTS_WITH_XBOX;
	return limit;
}

boolean cheats_console_object_allowed(
	void)
{
	long limit;

	if (!cheats_console_objects_counted())
		return TRUE;
	limit = cheats_console_objects_limit();
	if (limit > 0 && cheats_console_objects_made >= limit)
	{
		cheats_console_objects_refused("network.host_console_objects");
		return FALSE;
	}
	return TRUE;
}

boolean cheats_console_object_made(
	long object_index)
{
	if (object_index == NONE || !cheats_console_objects_counted())
		return TRUE;
	if (cheats_console_objects_xbox() &&
		DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index) >= CONSOLE_OBJECTS_XBOX_INDEX_LIMIT)
	{
		object_delete(object_index);
		cheats_console_objects_refused("an original Xbox plays, and the game has many objects");
		return FALSE;
	}
	cheats_console_objects_made++;
	return TRUE;
}

#ifdef NATIVE_FORGE_SIDECARS
static boolean forge_local_host(void)
{
	return network_game_forge_hosting() && network_game_is_splitscreen_local();
}
static boolean forge_physics_supported(void)
{
#ifdef HALO_GAME_BROWSER
	if (network_game_forge_hosting() && delta_peer_game_room_has(_delta_capability_forge_physics))
		return TRUE;
#endif
	return forge_local_host();
}

/* Adapt ChupathingyCE forge_physics.inc (1b732f52, GPL-3.0) to the
 * existing Forge handles. A negotiated match uses the same fixed poses. */
static struct forge_fixed_pose *forge_fixed_pose_get(long object_index)
{
	short index;
	for (index = 0; index < forge_fixed_count; index++)
		if (forge_fixed_poses[index].object_index == object_index)
			return &forge_fixed_poses[index];
	return NULL;
}

static void forge_fixed_pose_capture(struct forge_fixed_pose *pose, long object_index)
{
	struct object_datum const *object = object_get(object_index);
	pose->object_index = object_index;
	pose->position = object->object.position;
	pose->forward = object->object.forward;
	pose->up = object->object.up;
}

static unsigned char forge_placement_physics(long object_index, struct object_datum const *object)
{
	if (TEST_FLAG(object->object.flags, _object_forge_phased_bit))
		return FORGE_RECORD_PHYSICS_PHASED;
	return forge_fixed_pose_get(object_index) ? FORGE_RECORD_PHYSICS_FIXED : 0;
}

static void forge_apply_placement_physics(long object_index, unsigned char physics)
{
	if (physics == FORGE_RECORD_PHYSICS_PHASED)
		SET_FLAG(object_get(object_index)->object.flags, _object_forge_phased_bit, TRUE);
	else if (physics == FORGE_RECORD_PHYSICS_FIXED)
		forge_fixed_pose_capture(&forge_fixed_poses[forge_fixed_count++], object_index);

	if (physics && !forge_local_host())
		forge_remote_physics_active = TRUE;
}
#endif

boolean cheats_forge_remote_physics_active(void)
{
#ifdef NATIVE_FORGE_SIDECARS
	return forge_remote_physics_active;
#else
	return FALSE;
#endif
}

enum forge_physics_mode cheats_forge_object_physics(long object_index)
{
#ifdef NATIVE_FORGE_SIDECARS
	struct object_datum const *object = object_try_and_get(object_index);
	unsigned char physics;

	if (!object)
		return _forge_physics_refused;
	physics = forge_placement_physics(object_index, object);
	if (physics == FORGE_RECORD_PHYSICS_FIXED)
		return _forge_physics_fixed;
	if (physics == FORGE_RECORD_PHYSICS_PHASED)
		return _forge_physics_phased;
	return _forge_physics_normal;
#else
	(void)object_index;
	return _forge_physics_refused;
#endif
}

enum forge_physics_mode cheats_forge_network_physics(long object_index)
{
#ifdef NATIVE_FORGE_SIDECARS
	/* Ordinary objects keep their original network description. */
	if (forge_remote_physics_active && forge_copies[DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index)] == object_index)
		return cheats_forge_object_physics(object_index);
#else
	(void)object_index;
#endif
	return _forge_physics_refused;
}

void cheats_forge_receive_physics(long object_index, enum forge_physics_mode mode,
	real_point3d const *position, real_vector3d const *forward, real_vector3d const *up)
{
#ifdef NATIVE_FORGE_SIDECARS
	struct object_datum *object = object_get(object_index);
	struct forge_fixed_pose *fixed;

	if (mode < _forge_physics_normal || mode > _forge_physics_phased ||
		!TEST_FLAG(_object_mask_vehicle | _object_mask_weapon | _object_mask_equipment, object->object.type))
		return;
	fixed = forge_fixed_pose_get(object_index);
	if (mode == _forge_physics_fixed)
	{
		if (!fixed)
		{
			if (forge_fixed_count == NUMBEROF(forge_fixed_poses))
				return;
			fixed = &forge_fixed_poses[forge_fixed_count++];
			fixed->object_index = object_index;
		}
		/* Native object replication carries the edited home pose. While an
		 * item is carried the host omits its pose from world state updates. */
		fixed->position = *position;
		fixed->forward = *forward;
		fixed->up = *up;
	}
	else if (fixed)
		*fixed = forge_fixed_poses[--forge_fixed_count];
	SET_FLAG(object->object.flags, _object_forge_phased_bit, mode == _forge_physics_phased);
#else
	(void)object_index;
	(void)mode;
	(void)position;
	(void)forward;
	(void)up;
#endif
}

void cheats_forge_update(void)
{
#ifdef NATIVE_FORGE_SIDECARS
	short index = 0;
	forge_live_update();
	while (index < forge_fixed_count)
	{
		struct forge_fixed_pose const *pose = &forge_fixed_poses[index];
		long handle = pose->object_index;
		struct object_header_datum *header = object_header_try_and_get(handle);
		struct object_datum *object = object_try_and_get(handle);
		if (!header || TEST_FLAG(header->flags, _object_header_being_deleted_bit) ||
			!object || TEST_FLAG(object->object.damage_flags, _object_dead_bit))
		{
			forge_fixed_poses[index] = forge_fixed_poses[--forge_fixed_count];
			continue;
		}
		index++;
		if (object->object.parent_object_index != NONE)
			continue;
		if (distance_squared3d(&object->object.position, &pose->position) > 0.005f * 0.005f ||
			dot_product3d(&object->object.forward, &pose->forward) < 0.99999f ||
			dot_product3d(&object->object.up, &pose->up) < 0.99999f ||
			magnitude_squared3d(&object->object.translational_velocity) > 0.f ||
			magnitude_squared3d(&object->object.angular_velocity) > 0.f)
		{
			object_set_position(handle, &pose->position, &pose->forward, &pose->up);
			object = object_get(handle);
			object->object.translational_velocity = *global_zero_vector3d;
			object->object.angular_velocity = *global_zero_vector3d;
			SET_FLAG(object->object.flags, _object_at_rest_bit, TRUE);
		}
	}
#endif
}

static boolean forge_has_remote_players(void)
{
#ifdef NATIVE_FORGE_SIDECARS
	if (forge_local_host())
		return FALSE;
#endif
	return global_network_game_server_get() != NULL;
}

static struct object_datum *forge_placeable_object_get(long object_index)
{
	struct object_header_datum *header = object_header_try_and_get(object_index);
	struct object_datum *object = object_try_and_get(object_index);
	if (!header || TEST_FLAG(header->flags, _object_header_being_deleted_bit) ||
		!object || object->object.parent_object_index != NONE ||
		TEST_FLAG(object->object.damage_flags, _object_dead_bit))
		return NULL;
	if (TEST_FLAG(_object_mask_scenery | _object_mask_weapon | _object_mask_equipment | _object_mask_vehicle,
		object->object.type))
		return object;
#ifdef NATIVE_FORGE_SIDECARS
	/* Exact HMV-created devices can be edited. Native scenario bindings
	 * and live linked switches stay with the original map. */
	if (forge_local_host() && TEST_FLAG(_object_mask_device, object->object.type) &&
		forge_copies[DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index)] == object_index)
		return object;
#endif
	return NULL;
}

/* Port: Faber's Forge 3D selection uses the native world collision ray.
 * Guests and hosts both use the aiming vector of a living native unit. */
static boolean forge_unit_aim_collision(long unit_index, struct collision_result *hit, boolean select_phased)
{
	struct unit_datum *unit = unit_try_and_get(unit_index);
	real_point3d origin;
	real_vector3d ray;
	if (!unit || unit->object.parent_object_index != NONE ||
		TEST_FLAG(unit->object.damage_flags, _object_dead_bit))
		return FALSE;

#if defined(HALO_GAME_BROWSER) && !defined(HALO_WEB)
	if (!director_forge_flight_aim(unit_index, &origin, &ray))
#endif
	{
		unit_get_camera_position(unit_index, &origin);
		unit_get_aiming_vector(unit_index, &ray);
	}
	scale_vector3d(&ray, 20.0f, &ray);
	return collision_test_vector(_collision_test_for_line_of_sight_flags |
		FLAG(_collision_test_objects_weapons_bit) | FLAG(_collision_test_objects_equipment_bit) |
		(select_phased ? FLAG(_collision_test_forge_phased_objects_bit) : 0),
		&origin, &ray, unit_index, hit);
}

static boolean forge_aim_collision(struct collision_result *hit, boolean select_phased)
{
	return terminal_command_running && !network_game_distributed_client() &&
		!network_game_host_cheats_refused() && game_in_progress() &&
		forge_unit_aim_collision(player_control_get_unit_index(0), hit, select_phased);
}

static long forge_target_from_hit(struct collision_result const *hit)
{
	struct object_datum *object;

	if (hit->type != _collision_result_object)
		return NONE;

	object = forge_placeable_object_get(hit->object_index);
	if (!object || (object->object.type == _object_type_weapon && weapon_is_flag(hit->object_index)))
		return NONE;
	return hit->object_index;
}

long cheats_forge_aimed_object(long unit_index)
{
	struct collision_result hit;
	return game_in_progress() && forge_unit_aim_collision(unit_index, &hit, TRUE) ?
		forge_target_from_hit(&hit) : NONE;
}

long cheat_forge_target(void)
{
	struct collision_result hit;
	return forge_aim_collision(&hit, TRUE) ? forge_target_from_hit(&hit) : NONE;
}

/* Multiplayer applies the tag's loose-item scale on every peer in
 * game_engine_update_weapons. Only an override needs scale replication
 * or an explicit scale property in a saved layout. */
static real forge_layout_scale(struct object_datum const *object)
{
	real scale = object->object.scale;
	if ((object->object.type == _object_type_weapon || object->object.type == _object_type_equipment) &&
		scale > 0.f && scale < 100.f && scale != 1.f &&
		global_network_game_server_get() && !network_coop_active() &&
		scale == item_definition_get(object->definition_index)->item.scale)
		return 1.f;
	return scale;
}

static boolean forge_copy_scale_supported(real scale)
{
	return !global_network_game_server_get() || scale == 0.f || scale == 1.f ||
		(network_coop_active() && !cheats_console_objects_xbox() && scale > 0.f && scale < 100.f);
}

static struct object_datum *forge_layout_copy(long handle)
{
	struct object_header_datum *header = handle != NONE ? object_header_try_and_get(handle) : NULL;
	struct object_datum *object;

	if (!header || TEST_FLAG(header->flags, _object_header_being_deleted_bit))
		return NULL;
	object = object_try_and_get(handle);
	return object && !TEST_FLAG(object->object.damage_flags, _object_dead_bit) ? object : NULL;
}

/* Layout slots describe live copies. The existing network allowance
 * counts creations for the entire match, including copies later deleted. */
char const *cheats_forge_budget(char *text, short size)
{
	long slot, used = 0;
	long limit = global_network_game_server_get() ? cheats_console_objects_limit() : 0;
	for (slot = 0; slot < NUMBEROF(forge_copies); slot++)
		if (forge_copies[slot] != NONE && forge_layout_copy(forge_copies[slot]))
			used++;
	if (text && size > 0)
	{
		if (limit > 0)
			snprintf(text, size, "%ld/%d   |   %ld left", used, FORGE_SIDECAR_OBJECTS,
				MAX(0L, limit - cheats_console_objects_made));
		else
			snprintf(text, size, "%ld/%d", used, FORGE_SIDECAR_OBJECTS);
	}
	if (used >= FORGE_SIDECAR_OBJECTS)
		return "Layout full. Remove a copy.";
	if (limit > 0 && cheats_console_objects_made >= limit)
		return "Match creation limit reached.";
	return NULL;
}

static long forge_create_copy(struct object_placement_data *placement, real scale)
{
	long clone_index;

	if (!cheats_console_object_allowed() ||
		(network_game_forge_hosting() && cheats_forge_budget(NULL, 0)))
		return NONE;
	SET_FLAG(placement->flags, _new_object_never_automatically_delete_bit, TRUE);
	clone_index = object_new(placement);
	if (clone_index == NONE || !cheats_console_object_made(clone_index))
		return NONE;
	objects_scripting_set_scale(clone_index, scale, 0);
	forge_copies[DATUM_INDEX_TO_ABSOLUTE_INDEX(clone_index)] = clone_index;
	forge_last_copy = clone_index;
	forge_cleared_by_edit = FALSE;
	return clone_index;
}

/* port: Faber's native placement recipe (forge_3d_mode.c, e4ffe0fe), without
tag injection or an editor session. Copy placement, never live ownership,
inventory, AI, children or scenario-name bindings. */
static long forge_clone_at_position(
	long object_index,
	real_point3d const *position)
{
	struct object_datum *object;
	struct object_placement_data placement;
	long copy;
#ifdef NATIVE_FORGE_SIDECARS
	unsigned char physics;
#endif

	if (!terminal_command_running || network_game_distributed_client() || network_game_host_cheats_refused())
	{
		console_warning("forge_clone requires an allowed local or host console");
		return NONE;
	}
	object = forge_placeable_object_get(object_index);
	if (!object)
	{
		console_warning("forge_clone needs a live, unattached scenery, weapon, equipment or vehicle object");
		return NONE;
	}
	if (object->object.type == _object_type_weapon && weapon_is_flag(object_index))
	{
		console_warning("forge_clone cannot duplicate an objective weapon");
		return NONE;
	}
	/* port: native object creation does not replicate scenery. A host-only
	copy would leave the other machines without its geometry/collision. */
	if (forge_has_remote_players() && object->object.type == _object_type_scenery)
	{
		console_warning("forge_clone needs local play for scenery; network creation does not carry scenery");
		return NONE;
	}
	/* Co-op's existing object-looks message carries initial scale and refreshes
	missed creation. Native zero means the unscaled model, as does one.
	Ordinary multiplayer/Xbox has no scaled equivalent. Keep exactly
	the receiving scale bounds; never create a differently sized replica. */
	if (!forge_copy_scale_supported(forge_layout_scale(object)))
	{
		console_warning("forge_clone needs supported native co-op for scaled network objects (scale >0 and <100; no Xbox)");
		return NONE;
	}
	if (position)
	{
		struct location location;
		if (!game_in_progress() || !valid_real_point3d(position))
			return NONE;
		scenario_location_from_point(&location, position);
		if (location.cluster_index == NONE)
		{
			console_warning("forge_clone_at needs a position inside the active BSP");
			return NONE;
		}
	}
	object_placement_data_new(&placement, object->definition_index, NONE);
	placement.position = position ? *position : object->object.position;
	placement.forward = object->object.forward;
	placement.up = object->object.up;
	placement.owner_team_index = object->object.owner_team_index;
	placement.variant_number = object->object.variant_number;
	csmemcpy(placement.change_colors, object->object.base_change_colors, sizeof(placement.change_colors));
#ifdef NATIVE_FORGE_SIDECARS
	physics = forge_placement_physics(object_index, object);
	if (physics && !forge_physics_supported())
		return NONE;
	if (physics == FORGE_RECORD_PHYSICS_FIXED && forge_fixed_count == NUMBEROF(forge_fixed_poses))
		return NONE;
#endif
	/* object_new may move the source's storage; retain no pointer across it. */
	copy = forge_create_copy(&placement, object->object.scale);
#ifdef NATIVE_FORGE_SIDECARS
	if (copy != NONE && physics)
		forge_apply_placement_physics(copy, physics);
#endif
	return copy;
}

long cheat_forge_clone(long object_index)
{
	return forge_clone_at_position(object_index, NULL);
}

long cheat_forge_clone_at(long object_index, real_point3d const *position)
{
	return position ? forge_clone_at_position(object_index, position) : NONE;
}

boolean cheat_forge_pick(void)
{
	forge_selection = cheat_forge_target();
	if (forge_selection != NONE)
		return TRUE;

	console_warning("forge_pick needs a visible Forge object within 20 units");
	return FALSE;
}

/* A solid copy can share space with Phased pieces. Keep checking past
 * those pieces so they cannot hide a solid object behind them. */
static boolean forge_space_occupied(struct location const *location, real_point3d const *center,
	real radius, long ignore_object_index)
{
	long blockers[FORGE_SIDECAR_OBJECTS + 2];
	short index, count = objects_in_sphere(0, _object_mask_all & ~_object_mask_projectile,
		location, center, radius, blockers, NUMBEROF(blockers));

	for (index = 0; index < count; index++)
	{
		long object_index = blockers[index];
		struct object_datum const *blocker = object_get(object_index);
		if (object_index == ignore_object_index || TEST_FLAG(blocker->object.flags, _object_forge_phased_bit))
			continue;
		/* The broad phase includes the entire canopy of a tree. Use the
		 * same native contact test as physics for static map scenery. */
		if (blocker->object.type == _object_type_scenery &&
			forge_copies[DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index)] != object_index &&
			!collision_object_blocks_pill(object_index, center, 0.f, radius))
			continue;
		return TRUE;
	}
	/* A layout beyond the saved-object limit can fill this list. */
	return count == NUMBEROF(blockers);
}

/* Faber's aim-based placement uses the native collision contact. Keep the
 * source's orientation and let the usual physics settle the object. */
static boolean forge_aim_placement(long unit_index, long object_index, struct object_datum const *object,
	long ignore_object_index, real_point3d *position)
{
	struct collision_result hit;
	struct location location;
	real_point3d center;
	real_vector3d offset;
	real radius;
	/* Only the existing phased copy may overlap. A duplicate starts solid. */
	boolean phased = ignore_object_index == object_index && TEST_FLAG(object->object.flags, _object_forge_phased_bit);

	if (!forge_unit_aim_collision(unit_index, &hit, FALSE) || hit.type != _collision_result_structure || hit.plane.n.k < 0.7f)
	{
		console_warning("Forge needs visible ground within 20 units");
		return FALSE;
	}
	radius = object->object.bounding_sphere_radius;
	if (!valid_real(radius) || radius < 0.0f)
		return FALSE;

	if (object->object.type == _object_type_vehicle)
	{
		if (!physics_resting_placement(object_index, &hit.point, &hit.plane.n, ignore_object_index, !phased, position))
		{
			console_warning("Forge needs clear space for the vehicle");
			return FALSE;
		}
		scenario_location_from_point(&location, position);
		return location.cluster_index != NONE;
	}

	point_from_line3d(&hit.point, &hit.plane.n, radius + 0.06f, &center);
	if (!valid_real_point3d(&center))
		return FALSE;
	scenario_location_from_point(&location, &center);
	if (location.cluster_index == NONE || collision_test_sphere(&center, radius, NONE))
	{
		console_warning("Forge needs clear space around the target");
		return FALSE;
	}
	if (!phased && forge_space_occupied(&location, &center, radius, ignore_object_index))
	{
		console_warning("Forge needs clear space around the target");
		return FALSE;
	}

	vector_from_points3d(&object->object.bounding_sphere_center, &object->object.position, &offset);
	point_from_line3d(&center, &offset, 1.0f, position);
	if (!valid_real_point3d(position))
		return FALSE;
	scenario_location_from_point(&location, position);
	return location.cluster_index != NONE;
}

static long forge_place_copy(long unit_index, long object_index)
{
	struct object_datum const *object = forge_placeable_object_get(object_index);
	real_point3d position;

	if (!object)
	{
		console_warning("forge_place needs an object selected with forge_pick");
		return NONE;
	}
	if (!forge_aim_placement(unit_index, object_index, object, NONE, &position))
		return NONE;
	return forge_clone_at_position(object_index, &position);
}

/* The in-game browser enumerates already-loaded, native object definitions.
 * It uses the same map, host, copy and quota rules as the copy tools. */
static boolean forge_catalog_definition_allowed(long definition_index, unsigned long group)
{
	struct object_definition const *definition;

	if (group != 'vehi' && group != WEAPON_DEFINITION_TAG &&
		group != 'eqip' && group != 'scen')
		return FALSE;
	if (group == WEAPON_DEFINITION_TAG &&
		TEST_FLAG(weapon_definition_get(definition_index)->weapon.flags, _weapon_must_be_readied_bit))
		return FALSE;
	definition = object_definition_get(definition_index);
	return definition->object.model.index != NONE &&
		valid_real(definition->object.bounding_radius) && definition->object.bounding_radius >= 0.f;
}

short cheats_forge_catalog(long group, long *definitions, short capacity)
{
	return cheats_forge_catalog_search(group, definitions, capacity, "");
}

static char forge_search_character(char ch)
{
	if (ch == '-' || ch == '_') return ' ';
	return ch >= 'a' && ch <= 'z' ? ch - 'a' + 'A' : ch;
}

static boolean forge_search_matches(char const *path, char const *query)
{
	char const *leaf;
	if (!query || !*query) return TRUE;
	if (!path) return FALSE;
	leaf = strrchr(path, '\\');
	path = leaf ? leaf + 1 : path;
	for (; *path; path++)
	{
		int n = 0;
		while (query[n] && path[n] && forge_search_character(query[n]) == forge_search_character(path[n]))
			n++;
		if (!query[n]) return TRUE;
	}
	return FALSE;
}

short cheats_forge_catalog_search(long group, long *definitions, short capacity, char const *query)
{
	struct tag_iterator iterator;
	long definition_index;
	short count = 0;

	if (!game_in_progress() || !network_game_forge_hosting() || network_game_host_cheats_refused() ||
		network_game_distributed_client())
		return 0;
	/* Scenery is host-local. Check the roster once per query, then again at placement. */
	if (group == 'scen' && forge_has_remote_players())
		return 0;
	tag_iterator_new(&iterator, group);
	while ((definition_index = tag_iterator_next(&iterator)) != NONE && count < capacity)
		if (forge_catalog_definition_allowed(definition_index, group) &&
			(!query || !*query || forge_search_matches(tag_get_name(definition_index), query)))
			definitions[count++] = definition_index;
	return count;
}

void cheats_forge_catalog_select(long definition_index)
{
	forge_pending_definition = definition_index;
	forge_preview_clear = FALSE;
}

real cheats_forge_grid(boolean cycle)
{
	if (cycle)
		forge_catalog_grid = !forge_catalog_grid ? .05f : forge_catalog_grid == .05f ? .25f :
			forge_catalog_grid == .25f ? .5f : 0.f;
	return forge_catalog_grid;
}

long cheats_forge_preview(char *text, short size)
{
	if (forge_pending_definition == NONE) return NONE;
	if (forge_preview_clear)
		snprintf(text, size, "Clear   %.2f   %.2f   %.2f", forge_preview_position.x,
			forge_preview_position.y, forge_preview_position.z);
	else
		snprintf(text, size, "Aim at clear, level ground");
	return forge_pending_definition;
}

static boolean forge_catalog_position(long definition_index, real_point3d *position);

boolean cheats_forge_catalog_pending(boolean click)
{
	boolean previous;
	if (forge_pending_definition == NONE)
		return FALSE;
	if (!click)
	{
		forge_preview_clear = forge_catalog_position(forge_pending_definition, &forge_preview_position);
		return TRUE;
	}
	previous = terminal_command_running;
	terminal_command_running = TRUE;
	if (cheats_forge_catalog_place(forge_pending_definition))
	{
		forge_pending_definition = NONE;
		hud_print_notice(0, "Placed at your crosshair");
	}
	else
	{
		char const *reason = cheats_forge_budget(NULL, 0);
		hud_print_notice(0, reason ? reason : "Aim at clear, level ground and click again");
	}
	terminal_command_running = previous;
	return TRUE;
}

static real forge_catalog_snap(real center, real offset, real spacing)
{
	return (real)floor((center - offset) / spacing + .5f) * spacing + offset;
}

static boolean forge_catalog_position(long definition_index, real_point3d *position)
{
	struct object_definition const *definition;
	struct collision_result hit;
	struct location location;
	real_point3d center;
	real radius;

	if (definition_index == NONE || !game_in_progress() || !network_game_forge_hosting() ||
		network_game_distributed_client() || network_game_host_cheats_refused() ||
		!forge_unit_aim_collision(player_control_get_unit_index(0), &hit, FALSE) || hit.type != _collision_result_structure || hit.plane.n.k < 0.7f ||
		(tag_get_group_tag(definition_index) == 'scen' && forge_has_remote_players()) ||
		!forge_catalog_definition_allowed(definition_index, tag_get_group_tag(definition_index)))
		return FALSE;

	definition = object_definition_get(definition_index);
	radius = MAX(definition->object.bounding_radius, 0.05f);
	point_from_line3d(&hit.point, &hit.plane.n, radius + 0.06f, &center);
	if (forge_catalog_grid > 0.f)
	{
		/* Snap the pivot, then verify support beneath the new center. Don't
		 * extend the original surface across a ledge or through a wall. */
		real_point3d probe = hit.point;
		real_vector3d down = { 0.f, 0.f, -1.f };
		struct collision_result floor_hit;
		probe.x = forge_catalog_snap(center.x, definition->object.bounding_offset.x, forge_catalog_grid);
		probe.y = forge_catalog_snap(center.y, definition->object.bounding_offset.y, forge_catalog_grid);
		probe.z = center.z - (radius + .06f) / hit.plane.n.k + .5f;
		if (!collision_test_vector(_collision_test_environment_flags | FLAG(_collision_test_front_facing_surfaces_bit),
			&probe, &down, NONE, &floor_hit) || floor_hit.type != _collision_result_structure ||
			!(floor_hit.plane.n.k >= .7f))
			return FALSE;
		center = floor_hit.point;
		center.z += (radius + .06f) / floor_hit.plane.n.k;
	}
	scenario_location_from_point(&location, &center);
	if (location.cluster_index == NONE || collision_test_sphere(&center, radius, NONE) ||
		forge_space_occupied(&location, &center, radius, NONE))
		return FALSE;

	position->x = center.x - definition->object.bounding_offset.x;
	position->y = center.y - definition->object.bounding_offset.y;
	position->z = center.z - definition->object.bounding_offset.z;
	scenario_location_from_point(&location, position);
	return location.cluster_index != NONE;
}

boolean cheats_forge_catalog_place(long definition_index)
{
	struct object_placement_data placement;
	real_point3d position;
	long clone;
	if (!terminal_command_running || !forge_catalog_position(definition_index, &position))
		return FALSE;
	object_placement_data_new(&placement, definition_index, NONE);
	placement.position = position;
	clone = forge_create_copy(&placement, 1.f);
	if (clone != NONE)
		forge_selection = clone;
	return clone != NONE;
}

long cheats_forge_selection(void)
{
	struct object_datum const *object = forge_placeable_object_get(forge_selection);
	return object ? object->definition_index : NONE;
}

long cheat_forge_place(void)
{
	if (!terminal_command_running || network_game_distributed_client() ||
		network_game_host_cheats_refused() || !game_in_progress())
		return NONE;
	return forge_place_copy(player_control_get_unit_index(0), forge_selection);
}

/* A copied vehicle's factory weapon is created with the vehicle as
 * its owner and is attached when readied. Stock object deletion already
 * removes that attachment. Any rider or independently owned child blocks edits. */
static boolean forge_editable_children(long object_index, struct object_datum const *object)
{
	long child_index = object->object.first_child_object_index;
	while (child_index != NONE)
	{
		struct item_datum const *child = item_try_and_get(child_index);
		if (object->object.type != _object_type_vehicle || !child ||
			child->object.type != _object_type_weapon || child->object.parent_object_index != object_index ||
			child->object.owner_object_index != object_index || child->object.owner_player_index != NONE ||
			child->object.name_index != NONE || child->object.first_child_object_index != NONE ||
			!TEST_FLAG(child->item.flags, _item_attached_to_unit_bit) ||
			TEST_FLAG(child->item.flags, _item_belongs_to_player_bit) || weapon_is_flag(child_index))
			return FALSE;
		child_index = child->object.next_object_index;
	}
	return TRUE;
}

static struct object_datum *forge_editable_copy_authorized(long object_index)
{
	long slot;
	struct object_header_datum *header;
	struct object_datum *object;
	struct item_datum *item;

	if (object_index == NONE || !game_in_progress() ||
		network_game_distributed_client() || network_game_host_cheats_refused())
		return NULL;

	slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index);
	if (!VALID_INDEX(slot, NUMBEROF(forge_copies)) || forge_copies[slot] != object_index)
		return NULL;
	header = object_header_try_and_get(object_index);
	if (!header || TEST_FLAG(header->flags, _object_header_being_deleted_bit))
		return NULL;

	/* Native edits cannot disturb riders, owned equipment or scenario objects. */
	object = forge_placeable_object_get(object_index);
	if (!object || object->object.name_index != NONE || object->object.owner_player_index != NONE ||
		!forge_editable_children(object_index, object))
		return NULL;

	item = item_try_and_get(object_index);
	if (item && (item->item.flags & (FLAG(_item_attached_to_unit_bit) | FLAG(_item_belongs_to_player_bit))))
		return NULL;
	if (object->object.type == _object_type_weapon && weapon_is_flag(object_index))
		return NULL;

	return object;
}

/* Keep the host's editable layout intact across the multiplayer item purge.
The normal pickup, explicit removal and map-reset paths still own deletion. */
boolean cheats_forge_keep_item(long object_index)
{
	return network_game_forge_hosting() && forge_editable_copy_authorized(object_index) != NULL;
}

static struct object_datum *forge_editable_copy(long object_index)
{
	return terminal_command_running ? forge_editable_copy_authorized(object_index) : NULL;
}

boolean cheats_forge_physics_available(void)
{
#ifdef NATIVE_FORGE_SIDECARS
	return forge_physics_supported();
#else
	return FALSE;
#endif
}

#ifdef NATIVE_FORGE_SIDECARS
static boolean forge_phase_exit_clear(long object_index, struct object_datum const *object)
{
	struct location location;
	real_point3d const *center = &object->object.bounding_sphere_center;
	real radius = object->object.bounding_sphere_radius;

	if (object->object.type == _object_type_vehicle)
	{
		struct physics_instance vehicle;
		long blocker_index;

		/* The vehicle is already resting against the BSP. Check other objects. */
		if (!physics_instance_new(&vehicle, object_index))
			return FALSE;
		if (!physics_placement_clear(&vehicle, object_index, FALSE, TRUE, &blocker_index))
		{
			struct object_datum const *blocker = object_try_and_get(blocker_index);
			if (blocker)
				error(_error_log, "Forge: %s prevents restoring solid collision.", tag_get_name(blocker->definition_index));
			return FALSE;
		}
		return TRUE;
	}

	scenario_location_from_point(&location, center);
	return location.cluster_index != NONE && !forge_space_occupied(&location, center, radius, object_index);
}

static boolean forge_can_set_copy_physics(long object_index, struct object_datum const *object,
	enum forge_physics_mode mode)
{
	return cheats_forge_physics_available() &&
		(forge_local_host() || TEST_FLAG(_object_mask_vehicle | _object_mask_weapon | _object_mask_equipment,
			object->object.type)) &&
		(mode != _forge_physics_fixed || forge_fixed_count < NUMBEROF(forge_fixed_poses) ||
			forge_fixed_pose_get(object_index));
}

static void forge_set_copy_physics(long object_index, struct object_datum *object, enum forge_physics_mode mode)
{
	struct forge_fixed_pose *fixed = forge_fixed_pose_get(object_index);

	if (fixed)
		*fixed = forge_fixed_poses[--forge_fixed_count];
	SET_FLAG(object->object.flags, _object_forge_phased_bit, FALSE);
	if (mode == _forge_physics_fixed)
	{
		forge_apply_placement_physics(object_index, FORGE_RECORD_PHYSICS_FIXED);
		object->object.translational_velocity = *global_zero_vector3d;
		object->object.angular_velocity = *global_zero_vector3d;
		SET_FLAG(object->object.flags, _object_at_rest_bit, TRUE);
#ifdef HALO_GAME_BROWSER
		if (!forge_local_host())
		{
			extern void network_objects_forge_physics_changed(long object_index);
			network_objects_forge_physics_changed(object_index);
		}
#endif
	}
	else
	{
		if (mode == _forge_physics_phased)
			forge_apply_placement_physics(object_index, FORGE_RECORD_PHYSICS_PHASED);
		SET_FLAG(object->object.flags, _object_at_rest_bit, FALSE);
		object_activate(object_index);
	}
}
#endif

/* The existing object state sender and placement writer see the same handle. */
static void forge_move_copy(long object_index, struct object_datum *object,
	real_point3d const *position, real_vector3d const *forward, real_vector3d const *up)
{
	object->object.translational_velocity = *global_zero_vector3d;
	object->object.angular_velocity = *global_zero_vector3d;
	SET_FLAG(object->object.flags, _object_at_rest_bit, FALSE);
	object_set_position(object_index, position, forward, up);
	forge_edit_revisions[DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index)]++;
	object_activate(object_index);
#ifdef NATIVE_FORGE_SIDECARS
	if (forge_fixed_count)
	{
		struct forge_fixed_pose *pose = forge_fixed_pose_get(object_index);
		if (pose)
			forge_fixed_pose_capture(pose, object_index);
	}
#endif
}

/* Adapt OpenCE-Forge's pose and property snapshots (SutlabSol/OpenCE-Forge). */
static boolean forge_remember_transform(long object_index, struct object_datum const *object,
	struct forge_move_snapshot *snapshot)
{
	if (object->object.type == _object_type_vehicle)
	{
		struct physics_instance vehicle;
		if (!physics_instance_new(&vehicle, object_index))
			return FALSE;
		snapshot->vehicle_pose = vehicle.world_matrix;
	}
	snapshot->object_index = object_index;
	snapshot->bsp_index = global_structure_bsp_index;
#ifdef NATIVE_FORGE_SIDECARS
	snapshot->physics = cheats_forge_object_physics(object_index);
#endif
	snapshot->position = object->object.position;
	snapshot->center = object->object.bounding_sphere_center;
	snapshot->forward = object->object.forward;
	snapshot->up = object->object.up;
	snapshot->radius = object->object.bounding_sphere_radius;
	snapshot->scale = object->object.scale;
	return TRUE;
}

static enum forge_physics_mode forge_cycle_copy_physics(long object_index)
{
#ifdef NATIVE_FORGE_SIDECARS
	struct object_datum *object = forge_editable_copy(object_index);
	enum forge_physics_mode current, next;
	struct forge_move_snapshot destination;

	if (!object)
		return _forge_physics_refused;
	current = cheats_forge_object_physics(object_index);
	next = current == _forge_physics_phased ? _forge_physics_normal :
		current == _forge_physics_fixed ? _forge_physics_phased : _forge_physics_fixed;
	if (!forge_can_set_copy_physics(object_index, object, next) ||
		(current == _forge_physics_phased && !forge_phase_exit_clear(object_index, object)) ||
		!forge_remember_transform(object_index, object, &forge_last_move))
		return _forge_physics_refused;

	forge_set_copy_physics(object_index, object, next);
	forge_edit_revisions[DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index)]++;
	destination = forge_last_move;
	destination.physics = next;
	forge_record_edit(&destination);
	return next;
#else
	(void)object_index;
	return _forge_physics_refused;
#endif
}

enum forge_physics_mode cheat_forge_cycle_physics(void)
{
	return forge_cycle_copy_physics(forge_selection);
}

/* Like ChupathingyCE's Forge history, retain the edited pose itself rather
 * than capturing the possibly shifted body when undo is requested. */
static void forge_commit_transform(long object_index, struct object_datum *object,
	real_point3d const *position, real_vector3d const *forward, real_vector3d const *up)
{
	struct forge_move_snapshot destination = { 0 };
	forge_move_copy(object_index, object, position, forward, up);
	if (forge_remember_transform(object_index, object, &destination))
		forge_record_edit(&destination);
	else
	{
		forge_count = forge_cursor;
		forge_forget_edits(object_index);
	}
}

#if defined(HALO_GAME_BROWSER) && !defined(HALO_WEB)
/* OpenCE-Forge (SutlabSol/OpenCE-Forge, 91099ce3) uses a ray-based grab and
 * snapped rotation. Preview the held pose locally and commit a single edit
 * through the existing native object, clearance and history paths on drop. */
static struct
{
	long object_index;
	short bsp_index;
	short turns;
	real distance;
	unsigned int revision;
} forge_grab = { NONE };

void cheats_forge_grab_cancel(void)
{
	forge_grab.object_index = NONE;
}

static boolean forge_grab_pose(struct object_datum const *object, long unit_index,
	real_matrix4x3 *pose, real_point3d *center, real_point3d *origin)
{
	real_vector3d ray, center_to_origin;
	real_vector3d forward = object->object.forward, up = object->object.up;
	real angle = DEGREES_TO_RADIANS(forge_grab.turns * 15);
	real sine = sinf(angle), cosine = cosf(angle);
	real_point3d position;

	if (forge_grab.revision != cheats_forge_edit_revision(forge_grab.object_index) ||
		forge_grab.bsp_index != global_structure_bsp_index ||
		!director_forge_flight_aim(unit_index, origin, &ray))
		return FALSE;

	point_from_line3d(origin, &ray, forge_grab.distance, center);
	vector_from_points3d(&object->object.bounding_sphere_center, &object->object.position, &center_to_origin);
	rotate_vector_about_axis(&center_to_origin, global_up3d, sine, cosine);
	rotate_vector_about_axis(&forward, global_up3d, sine, cosine);
	rotate_vector_about_axis(&up, global_up3d, sine, cosine);
	point_from_line3d(center, &center_to_origin, 1.f, &position);
	if (!valid_real_point3d(&position))
		return FALSE;
	matrix4x3_from_point_and_vectors(pose, &position, &forward, &up);
	return TRUE;
}

long cheats_forge_grab_preview(real_matrix4x3 *pose, real *radius)
{
	long object_index = forge_grab.object_index;
	struct object_datum const *object = forge_placeable_object_get(object_index);
	real_point3d center, origin;
	if (!object || !forge_grab_pose(object, player_control_get_unit_index(0), pose, &center, &origin))
		return NONE;
	pose->scale = object->object.scale;
	*radius = object->object.bounding_sphere_radius +
		distance3d(&object->object.position, &object->object.bounding_sphere_center);
	return object->definition_index;
}

static boolean forge_grab_drop(long unit_index, struct object_datum *object)
{
	long object_index = forge_grab.object_index;
	real_matrix4x3 pose;
	real_point3d center, origin;
	real_vector3d ray;
	struct location location;
	struct collision_result hit;
	real radius = object->object.bounding_sphere_radius;
	boolean phased = TEST_FLAG(object->object.flags, _object_forge_phased_bit);

	if (!forge_grab_pose(object, unit_index, &pose, &center, &origin))
		return FALSE;
	scenario_location_from_point(&location, &center);
	if (location.cluster_index == NONE)
		return FALSE;

	if (!phased)
	{
		vector_from_points3d(&origin, &center, &ray);
		if (collision_test_vector(_collision_test_environment_flags, &origin, &ray, object_index, &hit))
			return FALSE;
		if (object->object.type == _object_type_vehicle)
		{
			struct physics_instance vehicle;
			real_matrix4x3 old_pose, world_to_object, local_physics;
			if (!physics_instance_new(&vehicle, object_index))
				return FALSE;
			matrix4x3_from_point_and_vectors(&old_pose, &object->object.position,
				&object->object.forward, &object->object.up);
			matrix4x3_inverse(&old_pose, &world_to_object);
			matrix4x3_multiply(&world_to_object, &vehicle.world_matrix, &local_physics);
			matrix4x3_multiply(&pose, &local_physics, &vehicle.world_matrix);
			if (!physics_placement_clear(&vehicle, object_index, TRUE, TRUE, NULL))
				return FALSE;
		}
		else if (collision_test_sphere(&center, radius, NONE) ||
			forge_space_occupied(&location, &center, radius, object_index))
			return FALSE;
	}

	if (!forge_remember_transform(object_index, object, &forge_last_move))
		return FALSE;
	forge_commit_transform(object_index, object, &pose.position, &pose.forward, &pose.up);
	forge_selection = object_index;
	return TRUE;
}

void cheats_forge_grab_input(boolean grab, boolean rotate)
{
	long unit_index = player_control_get_unit_index(0);
	real_point3d origin;
	real_vector3d ray;
	struct object_datum *object;
	boolean was_terminal_command = terminal_command_running;

	if (!grab && !rotate)
		return;
	if (!director_forge_flight_aim(unit_index, &origin, &ray))
	{
		cheats_forge_grab_cancel();
		return;
	}
	terminal_command_running = TRUE;
	if (forge_grab.object_index != NONE)
	{
		object = forge_editable_copy(forge_grab.object_index);
		if (!object || forge_grab.bsp_index != global_structure_bsp_index)
			cheats_forge_grab_cancel();
		else if (forge_grab.revision != cheats_forge_edit_revision(forge_grab.object_index))
		{
			cheats_forge_grab_cancel();
			hud_print_notice(0, "Object changed. Grab it again.");
		}
		else
		{
			if (rotate)
				forge_grab.turns = (forge_grab.turns + 1) % 24;
			if (grab)
			{
				if (forge_grab_drop(unit_index, object))
					cheats_forge_grab_cancel();
				else
					hud_print_notice(0, "Move the object to a clear position");
			}
		}
	}
	else if (grab)
	{
		long selected = cheats_forge_aimed_object(unit_index);
		object = forge_editable_copy(selected);
		if (object && valid_real(object->object.bounding_sphere_radius) &&
			object->object.bounding_sphere_radius >= 0.f && object->object.bounding_sphere_radius < 19.f)
		{
			real_vector3d offset;
			vector_from_points3d(&origin, &object->object.bounding_sphere_center, &offset);
			forge_grab.distance = PIN(dot_product3d(&offset, &ray), object->object.bounding_sphere_radius + 0.5f, 20.f);
			forge_grab.bsp_index = global_structure_bsp_index;
			forge_grab.turns = 0;
			forge_grab.object_index = selected;
			forge_grab.revision = cheats_forge_edit_revision(selected);
		}
		else
			hud_print_notice(0, "Aim at an unused Forge copy");
	}
	terminal_command_running = was_terminal_command;
}
#endif

static boolean forge_move_selected_copy(long unit_index, long object_index)
{
	struct object_datum *object = forge_editable_copy(object_index);
	real_point3d position;

	if (!object || !forge_aim_placement(unit_index, object_index, object, object_index, &position) ||
		!forge_remember_transform(object_index, object, &forge_last_move))
		return FALSE;
	forge_commit_transform(object_index, object, &position, NULL, NULL);
	return TRUE;
}

boolean cheat_forge_move_selected(void)
{
	return forge_move_selected_copy(player_control_get_unit_index(0), forge_selection);
}

static boolean forge_settle_turned_vehicle(struct physics_instance *vehicle, long object_index,
	real_point3d *position, real_point3d *center, real radius, long *blocker_index)
{
	struct collision_result floor;
	real_vector3d down = { 0.f, 0.f, -radius };
	real lift;

	if (!collision_test_vector(_collision_test_environment_flags |
		FLAG(_collision_test_front_facing_surfaces_bit), position, &down, object_index, &floor) ||
		floor.type != _collision_result_structure || floor.plane.n.k < 0.7f ||
		!physics_placement_lift(vehicle, &floor.point, &floor.plane.n, &lift))
		return FALSE;

	/* Apply the support-plane clearance vertically so the pivot keeps its XY. */
	lift = (lift + 0.06f) / floor.plane.n.k;
	if (!valid_real(lift) || lift > radius)
		return FALSE;
	position->z += lift;
	center->z += lift;
	vehicle->world_matrix.position.z += lift;
	return physics_placement_clear(vehicle, object_index, TRUE,
		!TEST_FLAG(object_get(object_index)->object.flags, _object_forge_phased_bit), blocker_index);
}

static real_vector3d forge_yaw(real_vector3d v, real c, real s)
{
	real_vector3d turned = { c*v.i - s*v.j, s*v.i + c*v.j, v.k };
	return turned;
}

static boolean forge_rotate_copy(long object_index, real c, real s)
{
	struct object_datum *object = forge_editable_copy(object_index);
	real_point3d position, center;
	real_vector3d forward, up, offset;
	real radius;
	struct location location;

	if (!object)
	{
		console_warning("Forge rotation needs a selected, unused copy");
		return FALSE;
	}
	position = object->object.position;
	radius = object->object.bounding_sphere_radius;
	if (!valid_real_point3d(&position) || !valid_real(radius) || radius < 0.f)
		return FALSE;
	forward = forge_yaw(object->object.forward, c, s);
	up = forge_yaw(object->object.up, c, s);
	vector_from_points3d(&position, &object->object.bounding_sphere_center, &offset);
	offset = forge_yaw(offset, c, s);
	point_from_line3d(&position, &offset, 1.f, &center);
	if (!valid_real_point3d(&center))
		return FALSE;
	if (object->object.type == _object_type_vehicle)
	{
		struct physics_instance vehicle;
		long blocker_index;
		if (!physics_instance_new(&vehicle, object_index))
			return FALSE;
		vector_from_points3d(&position, &vehicle.world_matrix.position, &offset);
		offset = forge_yaw(offset, c, s);
		point_from_line3d(&position, &offset, 1.f, &vehicle.world_matrix.position);
		vehicle.world_matrix.forward = forward;
		vehicle.world_matrix.up = up;
		cross_product3d(&up, &forward, &vehicle.world_matrix.left);
		if (!physics_placement_clear(&vehicle, object_index, TRUE,
			!TEST_FLAG(object->object.flags, _object_forge_phased_bit), &blocker_index) &&
			(blocker_index != NONE || !TEST_FLAG(object->object.flags, _object_on_ground_bit) ||
			!forge_settle_turned_vehicle(&vehicle, object_index, &position, &center, radius, &blocker_index)))
		{
			struct object_datum const *blocker = object_try_and_get(blocker_index);
			char const *name = blocker ? tag_get_name(blocker->definition_index) : NULL;
			console_warning("Forge rotation needs space around the turned vehicle");
			if (name) console_warning("Forge rotation blocker: %s", name);
			return FALSE;
		}
	}
	else
	{
		scenario_location_from_point(&location, &center);
		if (location.cluster_index == NONE || collision_test_sphere(&center, radius, NONE) ||
			(!TEST_FLAG(object->object.flags, _object_forge_phased_bit) &&
			 forge_space_occupied(&location, &center, radius, object_index)))
			return FALSE;
	}
	/* Connect the turned bounding center to the BSP, as object placement does. */
	scenario_location_from_point(&location, &center);
	if (location.cluster_index == NONE || !forge_remember_transform(object_index, object, &forge_last_move))
		return FALSE;
	forge_commit_transform(object_index, object, &position, &forward, &up);
	return TRUE;
}

boolean cheat_forge_rotate_selected(void)
{
	return forge_rotate_copy(forge_selection, 0.f, 1.f);
}

boolean cheat_forge_turn_selected(short degrees)
{
	/* Fixed snap pairs keep the original quarter turn exact. Both the hull
	 * offset and the object's basis use the same rotation about world Z. */
	real c, s;
	switch (degrees)
	{
	case -5: case 5: c = .996194698f; s = .087155743f; break;
	case -15: case 15: c = .965925826f; s = .258819045f; break;
	case -45: case 45: c = s = .707106781f; break;
	case -90: case 90: c = 0.f; s = 1.f; break;
	default: return FALSE;
	}
	return forge_rotate_copy(forge_selection, c, degrees < 0 ? -s : s);
}

int cheats_forge_guest_edits_allowed(void)
{
#if defined(NATIVE_FORGE_SIDECARS) && defined(HALO_GAME_BROWSER)
	extern int config_boolean(char const *name);
	extern int p2p_hosting_public_game(void);
	return network_game_forge_hosting() && !forge_local_host() &&
		config_boolean("network.forge_guest_edits") && !p2p_hosting_public_game() &&
		!network_game_host_cheats_refused();
#else
	return 0;
#endif
}

static boolean forge_restore_transform(boolean redo)
{
	struct forge_edit const *edit;
	struct forge_move_snapshot const *target;
	long object_index;
	struct object_datum *object;
	struct location location;
	boolean restoring_phased = FALSE;
#ifdef NATIVE_FORGE_SIDECARS
	struct forge_move_snapshot const *source;
	boolean changing_physics;
#endif

	/* Pickups can expire outside Forge. Never replay against a recycled slot. */
	for (;;)
	{
		if (!cheats_forge_history_count(redo)) return FALSE;
		edit = &forge_history[redo ? forge_cursor : forge_cursor - 1];
		object_index = edit->before.object_index;
		if (object_try_and_get(object_index)) break;
		forge_forget_edits(object_index);
	}
	target = redo ? &edit->after : &edit->before;
	object = forge_editable_copy(object_index);
#ifdef NATIVE_FORGE_SIDECARS
	source = redo ? &edit->before : &edit->after;
	changing_physics = source->physics != target->physics;
#endif

	if (!object || target->bsp_index != global_structure_bsp_index ||
		object->object.scale != target->scale || !valid_real_point3d(&target->center) ||
		!valid_real_point3d(&target->position))
	{
		console_warning("Forge transform history needs the same unused copy in its original BSP");
		return FALSE;
	}

	restoring_phased = TEST_FLAG(object->object.flags, _object_forge_phased_bit);
#ifdef NATIVE_FORGE_SIDECARS
	if (cheats_forge_object_physics(object_index) != source->physics ||
		(changing_physics && !forge_can_set_copy_physics(object_index, object, target->physics)))
	{
		console_warning("Forge history cannot restore the recorded physics mode");
		return FALSE;
	}
	if (changing_physics)
		restoring_phased = target->physics == _forge_physics_phased;
#endif

	/* Match object_reconnect_to_map. A vehicle resting on a slope may have its
	 * origin inside the ground while its bounding center is in a valid leaf. */
	scenario_location_from_point(&location, &target->center);
	if (location.cluster_index == NONE)
		scenario_location_from_point(&location, &target->position);
	if (location.cluster_index == NONE)
	{
		console_warning("Forge transform history needs a previous position within the active BSP");
		return FALSE;
	}
	if (!restoring_phased && object->object.type == _object_type_vehicle)
	{
		struct physics_instance vehicle;
		long blocker_index;

		if (!physics_instance_new(&vehicle, object_index))
			return FALSE;
		vehicle.world_matrix = target->vehicle_pose;
		if (!physics_placement_clear(&vehicle, object_index, FALSE, TRUE, &blocker_index))
		{
			struct object_datum const *blocker = object_try_and_get(blocker_index);
			char const *name = blocker ? tag_get_name(blocker->definition_index) : NULL;
			console_warning("Forge needs clear space for the vehicle at its saved position");
			if (name) console_warning("Forge transform blocker: %08lx %s", (unsigned long)blocker_index, name);
			return FALSE;
		}
	}
	else if (!restoring_phased && forge_space_occupied(&location, &target->center, target->radius, object_index))
	{
		console_warning("Forge needs clear space around the copy's previous position");
		return FALSE;
	}

	forge_move_copy(object_index, object, &target->position, &target->forward, &target->up);
#ifdef NATIVE_FORGE_SIDECARS
	if (changing_physics)
		forge_set_copy_physics(object_index, object, target->physics);
#endif
	forge_cursor += redo ? 1 : -1;
	return TRUE;
}

boolean cheat_forge_undo_move(void)
{
	return forge_restore_transform(FALSE);
}

boolean cheat_forge_redo_move(void)
{
	return forge_restore_transform(TRUE);
}

static boolean forge_remove_copy(long object_index)
{
	long slot;
	if (!forge_editable_copy(object_index))
		return FALSE;
	/* Expiration or destruction of the last copy must never authorize an
	 * empty save. Only removing the final live copy in Forge can do so. */
	forge_cleared_by_edit = TRUE;
	for (slot = 0; slot < NUMBEROF(forge_copies); slot++)
		if (forge_copies[slot] != NONE && forge_copies[slot] != object_index &&
			forge_layout_copy(forge_copies[slot]))
		{
			forge_cleared_by_edit = FALSE;
			break;
		}
	object_delete(object_index);
	if (forge_last_copy == object_index) forge_last_copy = NONE;
	if (forge_selection == object_index) forge_selection = NONE;
	forge_forget_edits(object_index);
	return TRUE;
}

boolean cheats_forge_guest_edit(enum forge_guest_action action, long unit_index, long object_index)
{
	boolean old_terminal_state = terminal_command_running;
	boolean edited = FALSE;

	if (object_index == NONE || !cheats_forge_guest_edits_allowed())
		return FALSE;
	terminal_command_running = TRUE;
	switch (action)
	{
	case _forge_guest_rotate: edited = forge_rotate_copy(object_index, 0.f, 1.f); break;
	case _forge_guest_place: edited = forge_place_copy(unit_index, object_index) != NONE; break;
	case _forge_guest_move: edited = forge_move_selected_copy(unit_index, object_index); break;
	case _forge_guest_remove: edited = forge_remove_copy(object_index); break;
	case _forge_guest_cycle_physics: edited = forge_cycle_copy_physics(object_index) != _forge_physics_refused; break;
	default: break;
	}
	terminal_command_running = old_terminal_state;
	return edited;
}

boolean cheat_forge_undo(void)
{
	return forge_remove_copy(forge_last_copy);
}

boolean cheat_forge_remove_selected(void)
{
	return forge_remove_copy(forge_selection);
}


#ifdef NATIVE_FORGE_SIDECARS
/* Base-map OBJECT rows from OpenCE-Forge (SutlabSol, 91099ce3,
 * forge_runtime_tags.c and forge_3d_mode.c). AGPL-3.0-or-later. */
static char const forge_header[] = "[OpenCE Forge Map]";
static char const forge_author[] = "Forerunner";
static char const forge_object_scale[] = "OBJECT_SCALE|";

struct forge_sidecar_placement
{
	struct object_placement_data object;
	real scale;
	unsigned char physics;
};

static char const *forge_sidecar_leaf(char const *name)
{
	char const *a = strrchr(name, '\\'), *b = strrchr(name, '/');
	if (b && (!a || b > a)) a = b;
	return a ? a + 1 : name;
}

static boolean forge_layout_host(void)
{
	return network_game_get_game() && network_game_forge_hosting() && game_in_progress() &&
		terminal_command_running && !network_game_distributed_client() && !network_game_host_cheats_refused();
}

static boolean forge_sidecar_slot(char const **base, char reference[144], char path[1100], boolean saving)
{
	struct network_game const *game = network_game_get_game();
	char folder[1024];
	char const *family;

	if (!forge_layout_host())
		return FALSE;
	*base = forge_sidecar_leaf(game->map.name);
	if (!(*base)[0] || strlen(*base) >= 128 || strstr(*base, "..") ||
		strspn(*base, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-. @[]()+") != strlen(*base))
		return FALSE;
	family = strchr(*base, '@');
	if (family)
	{
		if (_stricmp(family, "@ce") || family == *base)
			return FALSE;
		snprintf(reference, 144, "custom_maps\\%.*s", (int)(family - *base), *base);
	}
	else
		snprintf(reference, 144, "%s", *base);
	platform_translate_path("z:\\custom_maps", folder, sizeof(folder));
	if (!posix_mcc_share_path_safe(folder))
		return FALSE;
	if (saving)
		posix_make_directory(folder);
	return snprintf(path, 1100, "%s/forge-%s.txt", folder, *base) < 1100 && posix_mcc_share_path_safe(path);
}

/* HMV and OpenCE-Forge share a facing convention. Campaign Live Link
 * must decode the same axes as Forge when checking a position-only edit. */
static void forge_layout_axes(real_euler_angles3d const *angles, real_vector3d *forward, real_vector3d *up)
{
	real cy = cosine(angles->yaw), sy = sine(angles->yaw);
	real cp = cosine(angles->pitch), sp = sine(angles->pitch);
	real cr = cosine(angles->roll), sr = sine(angles->roll);
	forward->i = cy * cp;
	forward->j = sy * cp;
	forward->k = sp;
	up->i = -cy * sp * cr + sy * sr;
	up->j = -sy * sp * cr - cy * sr;
	up->k = cp * cr;
}

static void forge_layout_angles(real_vector3d const *forward, real_vector3d const *up, real_euler_angles3d *angles)
{
	real pitch, yaw, roll, cp, sp, cy, sy;
	/* A nearly vertical forward vector still carries yaw, even when its
	 * Z component rounds to one. Only collapse roll at an actual pole. */
	real horizontal = square_root(forward->i * forward->i + forward->j * forward->j);
	pitch = arctangent(forward->k, horizontal);
	cp = cosine(pitch); sp = sine(pitch);
	if (horizontal == 0.f)
	{
		real sign = forward->k > 0.f ? -1.f : 1.f;
		yaw = arctangent(sign * up->j, sign * up->i);
		roll = 0.f;
	}
	else
	{
		yaw = arctangent(forward->j, forward->i);
		cy = cosine(yaw); sy = sine(yaw);
		roll = arctangent(sy * up->i - cy * up->j,
			-cy * sp * up->i - sy * sp * up->j + cp * up->k);
	}
	angles->yaw = yaw;
	angles->pitch = pitch;
	angles->roll = roll;
}

static boolean forge_layout_placement(unsigned long group, char const *path, real_point3d const *position,
	real_euler_angles3d const *angles, short team, boolean hmv, struct object_placement_data *placement)
{
	long definition;
	struct location location;

	/* ChupathingyCE Forge creates devices with object_new and leaves their
	 * scenario links to the map. Co-op assumes those devices already exist
	 * on each peer, so import machines, controls and light fixtures locally. */
	boolean device = hmv && forge_local_host() && (group == 'mach' || group == 'ctrl' || group == 'lifi');
	if ((!device && group != 'vehi' && group != 'weap' && group != 'eqip' && group != 'scen') ||
		(group == 'scen' && forge_has_remote_players()) ||
		strchr(path, '|') || team < NONE || team >= NUMBER_OF_SOLO_CAMPAIGN_TEAMS ||
		!valid_real_point3d(position) || !valid_real(angles->yaw) || !valid_real(angles->pitch) || !valid_real(angles->roll) ||
		angles->yaw < -2.f * M_PI || angles->yaw > 2.f * M_PI ||
		angles->pitch < -2.f * M_PI || angles->pitch > 2.f * M_PI || angles->roll < -2.f * M_PI || angles->roll > 2.f * M_PI)
		return FALSE;
	scenario_location_from_point(&location, position);
	definition = tag_loaded(group, path);
	if (location.cluster_index == NONE || definition == NONE ||
		(group == 'weap' && TEST_FLAG(weapon_definition_get(definition)->weapon.flags, _weapon_must_be_readied_bit)))
		return FALSE;
	object_placement_data_new(placement, definition, NONE);
	placement->position = *position;
	placement->owner_team_index = team;
	forge_layout_axes(angles, &placement->forward, &placement->up);
	return valid_real_vector3d_axes2(&placement->forward, &placement->up);
}

static boolean forge_sidecar_object(char const *line, struct object_placement_data *placement)
{
	char *fields;
	unsigned long group = strtoul(line, &fields, 10);
	real_point3d position;
	real_euler_angles3d angles;
	short team;
	char path[256];

	return !strncmp(fields, "|0|0|", 5) &&
		sscanf(fields + 5, "%f|%f|%f|%f|%f|%f|%3hd|%255[^\r\n]",
			&position.x, &position.y, &position.z, &angles.yaw, &angles.pitch, &angles.roll, &team, path) == 8 &&
		forge_layout_placement(group, path, &position, &angles, team, FALSE, placement);
}

static boolean forge_sidecar_base_matches(char const *name, char const *reference)
{
	static char const custom_maps[] = "custom_maps";
	if (!_strnicmp(reference, "custom_maps\\", sizeof(custom_maps)))
		return !_strnicmp(name, custom_maps, sizeof(custom_maps) - 1) &&
			(name[sizeof(custom_maps) - 1] == '\\' || name[sizeof(custom_maps) - 1] == '/') &&
			!_stricmp(name + sizeof(custom_maps), reference + sizeof(custom_maps));
	if (!_stricmp(name, reference))
		return TRUE;
	return (!_strnicmp(name, "levels\\", 7) || !_strnicmp(name, "levels/", 7)) &&
		!_stricmp(forge_sidecar_leaf(name), reference);
}

static boolean forge_sidecar_parse(char *text, char const *reference, struct forge_sidecar_placement *placements,
	short *count, char const **author)
{
	boolean header = FALSE, base_found = FALSE, state = FALSE;
	*author = NULL;
	*count = 0;
	while (*text)
	{
		char *line = text;
		text += strcspn(text, "\r\n");
		if (*text)
		{
			*text++ = 0;
			text += strspn(text, "\r\n");
		}
		if (!header)
		{
			if (strcmp(line, forge_header))
				return FALSE;
			header = TRUE;
		}
		else if (state)
		{
			if (!strncmp(line, forge_object_scale, sizeof(forge_object_scale) - 1))
			{
				char const *value = line + sizeof(forge_object_scale) - 1;
				char *end;
				real scale = strtof(value, &end);

				if (!*count || placements[*count - 1].scale != 0.f ||
					end == value || *end || !(scale > 0.f && scale < 100.f) ||
					!forge_copy_scale_supported(scale))
					return FALSE;
				placements[*count - 1].scale = scale;
			}
			else
			{
				if (*count >= FORGE_SIDECAR_OBJECTS || strncmp(line, "OBJECT|", 7) ||
					!forge_sidecar_object(line + 7, &placements[*count].object))
					return FALSE;
				placements[*count].scale = 0.f;
				placements[*count].physics = 0;
				(*count)++;
			}
		}
		else if (!strcmp(line, "[ForgeState]"))
			state = TRUE;
		else if (!strncmp(line, "Base Map: ", 10))
		{
			if (base_found || !forge_sidecar_base_matches(line + 10, reference))
				return FALSE;
			base_found = TRUE;
		}
		else if (!_strnicmp(line, "Author:", 7))
		{
			if (*author) return FALSE;
			*author = line + 7;
			if (**author == ' ') (*author)++;
		}
	}
	return state && base_found;
}

static void forge_sidecar_credit_load(char const *author)
{
	memset(&forge_hmv_metadata, 0, sizeof(forge_hmv_metadata));
	forge_hmv_metadata.author_present = author != NULL;
	if (author)
	{
		if (strlen(author) >= sizeof(forge_hmv_metadata.author) ||
			!forge_file_text_valid(author, sizeof(forge_hmv_metadata.author)))
			forge_hmv_metadata.credit_unavailable = TRUE;
		else
			strcpy(forge_hmv_metadata.author, author);
	}
}

static char const *forge_layout_author(void)
{
	if (forge_hmv_metadata.title[0] || forge_hmv_metadata.author_present)
		return forge_hmv_metadata.author;
	return forge_author;
}

static boolean forge_sidecar_credit_matches(char const *author)
{
	/* Never claim an unobserved creator's slot, even for a same-name import. */
	return author && (!strcmp(author, forge_author) ||
		(forge_sidecar_version.size && !strcmp(author, forge_layout_author())));
}

static boolean forge_layout_pose(long handle, struct object_datum const *object, boolean campaign,
	unsigned long *tag_group, char const **tag_path, real_euler_angles3d *angles)
{
	char const *path;
	unsigned long group;
	struct location location;

	if (!forge_placeable_object_get(handle) || (!campaign && object->object.name_index != NONE) ||
		object->object.owner_player_index != NONE ||
		object->object.owner_team_index < NONE || object->object.owner_team_index >= NUMBER_OF_SOLO_CAMPAIGN_TEAMS)
		return FALSE;
	group = tag_get_group_tag(object->definition_index);
	path = tag_get_name(object->definition_index);
	if (!path || !path[0] || strlen(path) > 255 ||
		strpbrk(path, "|\r\n") || tag_loaded(group, path) != object->definition_index ||
		object->object.variant_number != 0 || !forge_copy_scale_supported(forge_layout_scale(object)) ||
		(object->object.scale != 0.f && !(object->object.scale > 0.f && object->object.scale < 100.f)) ||
		(group == 'scen' && !campaign && forge_has_remote_players()) ||
		(group == 'weap' && weapon_is_flag(handle)) ||
		!valid_real_point3d(&object->object.position) ||
		!valid_real_vector3d_axes2(&object->object.forward, &object->object.up))
		return FALSE;
	scenario_location_from_point(&location, &object->object.position);
	if (location.cluster_index == NONE)
		return FALSE;
	forge_layout_angles(&object->object.forward, &object->object.up, angles);
	*tag_group = group;
	*tag_path = path;
	return TRUE;
}

static boolean forge_sidecar_capture(char *text, char const *base, char const *reference, posix_ulong *size)
{
	boolean had_copies = FALSE;
	short count = 0;
	long slot;
	int written = snprintf(text, FORGE_SIDECAR_BYTES, "%s\r\nForgeSource=UserCreated\r\nMap Name: %s\r\nBase Map: %s\r\nAuthor: %s\r\n[ForgeState]\r\n",
		forge_header, base, reference, forge_layout_author());

	if (written < 0 || written >= FORGE_SIDECAR_BYTES)
		return FALSE;
	*size = (posix_ulong)written;
	for (slot = 0; slot < NUMBEROF(forge_copies); slot++)
	{
		long handle = forge_copies[slot];
		struct object_datum *object = forge_layout_copy(handle);
		char const *path;
		unsigned long group;
		real_euler_angles3d angles;
		char scale_row[48] = "";

		if (!object)
			continue;
		had_copies = TRUE;
		if (++count > FORGE_SIDECAR_OBJECTS || !forge_layout_pose(handle, object, FALSE, &group, &path, &angles) ||
			TEST_FLAG(_object_mask_device, object->object.type) || forge_placement_physics(handle, object))
			return FALSE;
		/* Keep the upstream OBJECT row readable. Older editors ignore the
		 * optional property and place these objects at their default scale. */
		if (object->object.scale != 0.f && forge_layout_scale(object) != 1.f)
			snprintf(scale_row, sizeof(scale_row), "%s%.9g\r\n", forge_object_scale, object->object.scale);
		written = snprintf(text + *size, FORGE_SIDECAR_BYTES - *size,
			"OBJECT|%lu|0|0|%.6f|%.6f|%.6f|%.6f|%.6f|%.6f|%d|%s\r\n%s", group,
			object->object.position.x, object->object.position.y, object->object.position.z,
			angles.yaw, angles.pitch, angles.roll, (int)object->object.owner_team_index, path, scale_row);
		if (written < 0 || (posix_ulong)written >= FORGE_SIDECAR_BYTES - *size)
			return FALSE;
		*size += (posix_ulong)written;
	}
	/* Saving after an intentional removal may leave an empty layout.
	 * A freshly opened session cannot accidentally overwrite its save. */
	return had_copies || forge_cleared_by_edit;
}

static boolean forge_sidecar_restore(struct forge_sidecar_placement const *placements, short count, short *missing)
{
	long created[FORGE_SIDECAR_OBJECTS], slot, previous_count = cheats_console_objects_made;
	boolean was_cleared = forge_cleared_by_edit;
	short index;

	if (cheats_console_objects_counted())
	{
		long limit = cheats_console_objects_limit();
		if (limit > 0 && count > MAX(0L, limit - previous_count))
		{
			*missing = (short)(count - MAX(0L, limit - previous_count));
			return FALSE;
		}
	}
	for (slot = 0; slot < NUMBEROF(forge_copies); slot++)
		if (forge_copies[slot] != NONE && object_try_and_get(forge_copies[slot]))
			return FALSE; /* Load onto a fresh layout, never duplicate existing copies. */
	for (index = 0; index < count; index++)
	{
		struct forge_sidecar_placement const *saved = &placements[index];
		struct object_placement_data placement = saved->object;
		created[index] = forge_create_copy(&placement, saved->scale);
		if (created[index] == NONE)
		{
			while (index > 0)
			{
				long handle = created[--index];
				forge_copies[DATUM_INDEX_TO_ABSOLUTE_INDEX(handle)] = NONE;
				object_delete(handle);
			}
			forge_last_copy = NONE;
			forge_cleared_by_edit = was_cleared;
			cheats_console_objects_made = previous_count;
			return FALSE;
		}
		/* Native vehicle birth raises the hull above the input position.
		 * Apply the saved pose to the new copy before the next physics tick. */
		object_set_position(created[index], &saved->object.position,
			&saved->object.forward, &saved->object.up);
	}
	/* Loaded placements are the new baseline. Creation internally marks the
	 * final row as undoable, and an old preview can consume the next click.
	 * Clear both only after the entire restore succeeds. */
	forge_last_copy = NONE;
	cheats_forge_catalog_select(NONE);
	forge_cleared_by_edit = FALSE;
	forge_cursor = forge_count = 0;
	forge_selection = NONE;
	forge_fixed_count = 0;
	for (index = 0; index < count; index++)
		forge_apply_placement_physics(created[index], placements[index].physics);
	return TRUE;
}
#endif

boolean cheat_forge_sidecar(boolean saving, short *missing)
{
#ifdef NATIVE_FORGE_SIDECARS
	char const *base, *author = NULL;
	char reference[144], path[1100], lock_path[1105];
	struct forge_slot_version current;
	struct forge_sidecar_placement *placements;
	char *text;
	int lock = -1, read;
	posix_ulong size;
	short count;
	boolean success = FALSE;

	*missing = 0;
	if (!forge_sidecar_slot(&base, reference, path, saving))
		return FALSE;
	text = malloc(FORGE_SIDECAR_BYTES + 1);
	placements = malloc(FORGE_SIDECAR_OBJECTS * sizeof(*placements));
	if (!text || !placements)
		goto done;
	if (saving)
	{
		snprintf(lock_path, sizeof(lock_path), "%s.lock", path);
		lock = posix_gear_lock(lock_path);
		if (lock < 0)
			goto done;
	}
	read = posix_gear_read(path, text, FORGE_SIDECAR_BYTES, &size);
	if (read < 0 || (read && memchr(text, 0, size)))
		goto done;
	current = forge_slot_fingerprint(text, read ? (int)size : 0);
	if (saving && forge_slot_changed(forge_sidecar_version, current))
	{
		*missing = _forge_layout_changed;
		goto done;
	}
	text[size] = 0;
	if (read && !forge_sidecar_parse(text, reference, placements, &count, &author))
		goto done;
	if (saving)
	{
		if (forge_hmv_metadata.credit_unavailable || (read && !forge_sidecar_credit_matches(author)))
		{
			*missing = _forge_layout_credit;
			goto done;
		}
		success = forge_sidecar_capture(text, base, reference, &size) && posix_gear_replace(path, text, size);
		if (success)
			forge_sidecar_version = forge_slot_fingerprint(text, (int)size);
	}
	else if (read)
	{
		success = forge_sidecar_restore(placements, count, missing);
		if (success)
		{
			forge_sidecar_version = current;
			forge_sidecar_credit_load(author);
		}
	}
done:
	posix_gear_unlock(lock);
	free(placements);
	free(text);
	return success;
#else
	(void)saving;
	return FALSE;
#endif
}

#ifdef NATIVE_FORGE_SIDECARS
static char const forge_hmv_title[] = "Forerunner placements";

static boolean forge_hmv_folder(char map[FORGE_FILE_MAP_NAME_SIZE], char folder[1060], boolean saving, boolean live)
{
	char root[1024];
	char const *scenario;
	size_t i, length;

	if ((!live && !forge_layout_host()) || global_scenario_index == NONE)
		return FALSE;
	scenario = tag_get_name(global_scenario_index);
	if (!scenario)
		return FALSE;
	scenario = forge_sidecar_leaf(scenario);
	length = strlen(scenario);
	if (length >= FORGE_FILE_MAP_NAME_SIZE)
		return FALSE;
	for (i = 0; i <= length; i++)
		map[i] = scenario[i] >= 'A' && scenario[i] <= 'Z' ? scenario[i] - 'A' + 'a' : scenario[i];
	if (!forge_file_map_name_valid(map))
		return FALSE;

	/* Chupathingy layouts are directly under the save root. Translating
	 * through an emulated Xbox drive would add a separate drive folder. */
	if (snprintf(root, sizeof(root), "%s/forge", platform_save_root()) >= sizeof(root) ||
		snprintf(folder, 1060, "%s/%s", root, map) >= 1060 ||
		!posix_mcc_share_path_safe(root) || !posix_mcc_share_path_safe(folder))
		return FALSE;
	if (saving)
	{
		posix_make_directory(root);
		posix_make_directory(folder);
	}
	return TRUE;
}

static boolean forge_hmv_capture(struct forge_file_layout *layout, char const *map, long campaign_handle)
{
	boolean had_copies = FALSE;
	long slot;

	memset(layout, 0, sizeof(*layout));
	strcpy(layout->map_name, map);
	if (forge_hmv_metadata.credit_unavailable) return FALSE;
	if (forge_hmv_metadata.title[0])
	{
		strcpy(layout->title, forge_hmv_metadata.title);
		strcpy(layout->author, forge_hmv_metadata.author);
		strcpy(layout->description, forge_hmv_metadata.description);
		strcpy(layout->date, forge_hmv_metadata.date);
	}
	else
	{
		strcpy(layout->title, forge_hmv_title);
		strcpy(layout->author, forge_layout_author());
	}
	layout->map_hash = (unsigned int)cache_files_get_checksum();
	for (slot = 0; slot < (campaign_handle != NONE ? 1 : NUMBEROF(forge_copies)); slot++)
	{
		boolean campaign = campaign_handle != NONE;
		long handle = campaign ? campaign_handle : forge_copies[slot];
		struct object_datum *object = campaign ? forge_placeable_object_get(handle) : forge_layout_copy(handle);
		struct forge_file_record *record;
		char const *path;
		unsigned long group;
		real_euler_angles3d angles;
		short i;

		if (!object)
			continue;
		had_copies = TRUE;
		if (layout->record_count >= FORGE_SIDECAR_OBJECTS ||
			(object->object.scale != 0.f && forge_layout_scale(object) != 1.f) ||
			!forge_layout_pose(handle, object, campaign, &group, &path, &angles) ||
			!forge_file_path_valid(path, (int)strlen(path)))
			return FALSE;
		for (i = 0; i < layout->path_count; i++)
			if (layout->paths[i].group_tag == group && !strcmp(layout->paths[i].path, path))
				break;
		if (i == layout->path_count)
		{
			layout->paths[i].group_tag = (unsigned int)group;
			strcpy(layout->paths[i].path, path);
			layout->path_count++;
		}
		record = &layout->records[layout->record_count++];
		record->path_index = (unsigned short)i;
		record->kind = _forge_record_object;
		record->team = (signed char)object->object.owner_team_index;
		memcpy(record->position, object->object.position.n, sizeof(record->position));
		memcpy(record->angles, angles.n, sizeof(record->angles));
		record->count = 1;
		record->flags = FORGE_RECORD_PLACE_AT_START |
			(campaign ? FORGE_RECORD_PHYSICS_FIXED : forge_placement_physics(handle, object));
	}
	return had_copies || (campaign_handle == NONE && forge_cleared_by_edit);
}

static boolean forge_hmv_object_record(struct forge_file_layout const *layout,
	struct forge_file_record const *record)
{
	return record->kind == _forge_record_object &&
		(record->flags & ~FORGE_RECORD_PHYSICS_MASK) == FORGE_RECORD_PLACE_AT_START &&
		!record->game_types && !record->variant && !record->respawn_seconds && !record->ai_team &&
		!record->ai_behavior && !record->ai_route && !record->ai_options && record->count == 1 &&
		record->path_index < layout->path_count;
}

/* Validated layouts may still contain properties that the current native
 * placement path cannot express. Refuse the entire batch before spawning. */
static short forge_hmv_placement_error(struct forge_file_layout const *layout, struct forge_sidecar_placement *placements)
{
	short i;
	if (layout->map_hash != (unsigned int)cache_files_get_checksum()) return _forge_layout_base;
	if (layout->pack_count) return _forge_layout_pack;
	if (layout->flags) return _forge_layout_rules;
	if (layout->record_count > FORGE_SIDECAR_OBJECTS) return layout->record_count - FORGE_SIDECAR_OBJECTS;
	for (i = 0; i < layout->record_count; i++)
	{
		struct forge_file_record const *record = &layout->records[i];
		struct forge_file_path const *path;
		real_point3d position;
		real_euler_angles3d angles;
		unsigned char physics = record->flags & FORGE_RECORD_PHYSICS_MASK;
		if (!forge_hmv_object_record(layout, record))
			return record->respawn_seconds ? _forge_layout_timer : _forge_layout_rules;
		if (physics && !forge_physics_supported()) return _forge_layout_physics;
		path = &layout->paths[record->path_index];
		memcpy(position.n, record->position, sizeof(record->position));
		memcpy(angles.n, record->angles, sizeof(record->angles));
		if (!forge_layout_placement(path->group_tag, path->path, &position, &angles, record->team, TRUE, &placements[i].object))
			return _forge_layout_object;
		placements[i].scale = 1.f;
		placements[i].physics = physics;
	}
	return 0;
}
static boolean forge_live_host(void)
{
	if (forge_local_host())
		return TRUE;
#ifdef HALO_GAME_BROWSER
	{
		extern int config_boolean(char const *name);
		extern int p2p_hosting_public_game(void);
		return !config_boolean("network.online") && !p2p_hosting_public_game() &&
			forge_physics_supported();
	}
#else
	return FALSE;
#endif
}

static long forge_live_campaign_object(void)
{
#ifdef HALO_GAME_BROWSER
	extern int config_boolean(char const *name);
	extern int p2p_hosting_public_game(void);
	short name_index;
	long handle;
	struct object_datum *object;

	if (game_connection() != _game_connection_network_server || !network_coop_active() ||
		network_regional_bsp_active() || coop_enemies_firefight_active() ||
		config_boolean("network.online") || p2p_hosting_public_game() || cinematic_in_progress())
		return NONE;
	name_index = scenario_object_name_index_from_string(global_scenario_get(), forge_live_campaign_name);
	if (name_index == NONE)
		return NONE;
	handle = object_index_from_name_index(name_index);
	object = forge_placeable_object_get(handle);
	if (!object || object->object.type != _object_type_scenery ||
		object->object.name_index != name_index || object->object.animation.animation_graph_index != NONE ||
		!TEST_FLAG(object->object.flags, _object_connected_to_map_bit))
		return NONE;
	return handle;
#else
	return NONE;
#endif
}

/* Moving a copy and undoing the edit between polls can restore the
 * same transform. Invalidate the outstanding request just as Forge does
 * for a guest selection. Named campaign scenery has no Forge history. */
static boolean forge_live_changed(long handle, struct object_datum const *object, boolean campaign)
{
	return handle != forge_live_handle ||
		(!campaign && forge_live_edit_revision != cheats_forge_edit_revision(handle)) ||
		distance_squared3d(&object->object.position, &forge_live_position) > 0.000001f ||
		dot_product3d(&object->object.forward, &forge_live_forward) < 0.99999f ||
		dot_product3d(&object->object.up, &forge_live_up) < 0.99999f;
}

static boolean forge_live_campaign_position(struct forge_file_layout const *layout,
	struct object_datum const *object, char const *path, real_point3d *position)
{
	struct forge_file_record const *record = &layout->records[0];
	real_euler_angles3d angles;
	real_vector3d forward, up;

	if (layout->flags || layout->pack_count || layout->map_hash != (unsigned int)cache_files_get_checksum() ||
		!forge_hmv_object_record(layout, record) ||
		record->flags != (FORGE_RECORD_PLACE_AT_START | FORGE_RECORD_PHYSICS_FIXED) ||
		layout->paths[0].group_tag != 'scen' || strcmp(layout->paths[0].path, path) ||
		record->team != object->object.owner_team_index)
		return FALSE;
	memcpy(angles.n, record->angles, sizeof(record->angles));
	forge_layout_axes(&angles, &forward, &up);
	if (dot_product3d(&forward, &object->object.forward) <= 0.99999f ||
		dot_product3d(&up, &object->object.up) <= 0.99999f)
		return FALSE;
	memcpy(position->n, record->position, sizeof(record->position));
	return valid_real_point3d(position);
}

static boolean forge_live_position_clear(long handle, struct object_datum const *object,
	real_point3d const *position, boolean campaign)
{
	real_point3d center;
	real_vector3d offset, sweep, translation;
	struct location location;
	struct collision_result hit;
	boolean phased = !campaign && TEST_FLAG(object->object.flags, _object_forge_phased_bit);
	unsigned long sweep_flags = _collision_test_environment_flags;

	if (phased)
		sweep_flags &= ~FLAG(_collision_test_objects_bit);

	vector_from_points3d(&object->object.position, &object->object.bounding_sphere_center, &offset);
	point_from_line3d(position, &offset, 1.f, &center);
	vector_from_points3d(&object->object.bounding_sphere_center, &center, &sweep);
	scenario_location_from_point(&location, &center);
	if (location.cluster_index == NONE ||
		collision_test_vector(sweep_flags, &object->object.bounding_sphere_center, &sweep, handle, &hit))
		return FALSE;

	if (object->object.type == _object_type_vehicle)
	{
		struct physics_instance vehicle;
		if (!physics_instance_new(&vehicle, handle))
			return FALSE;
		vector_from_points3d(&object->object.position, position, &translation);
		point_from_line3d(&vehicle.world_matrix.position, &translation, 1.f, &vehicle.world_matrix.position);
		return physics_placement_clear(&vehicle, handle, TRUE, !phased, NULL);
	}
	if (collision_test_sphere(&center, object->object.bounding_sphere_radius, NONE))
	{
		struct collision_feature_list features;
		struct collision_plane contact;
		real_point3d floor_ray = *position;
		real_vector3d down = {0};
		real radius = object->object.bounding_sphere_radius;
		real floor_tolerance;
		unsigned long flags = _collision_test_environment_flags;

		/* Authored scenery can sit below the bottom of its render sphere.
		 * Measure the actual supporting floor, then still test other contacts. */
		if (!campaign || !valid_real(radius) || radius <= 0.f)
			return FALSE;
		floor_ray.z += 0.01f;
		down.k = -0.025f;
		if (!collision_test_vector(flags, &floor_ray, &down, handle, &hit) ||
			hit.plane.n.k < 0.99f || position->z < hit.point.z - 0.001f)
			return FALSE;
		floor_tolerance = radius - (center.z - hit.point.z) + 0.002f;
		if (floor_tolerance <= 0.f ||
			!collision_get_bsp_features_in_sphere(global_structure_bsp_index_get(), flags, &center,
				radius + 0.01f, 0.f, radius, handle, &features) ||
			collision_features_test_point_with_floor_tolerance(&features, &center, floor_tolerance, &contact))
			return FALSE;
	}
	return phased || !forge_space_occupied(&location, &center, object->object.bounding_sphere_radius, handle);
}

/* Spark sends one native HMV placement against the last observed revision.
 * A process token scopes the files. The Forge host owns each edit and native
 * Forge history and object replication carry the result. */
static void forge_live_update(void)
{
	static boolean configured;
	static unsigned int poll;
	static unsigned char bytes[FORGE_FILE_MAXIMUM_SIZE];
	static struct forge_file_layout layout;
	struct forge_sidecar_placement placement;
	char map[FORGE_FILE_MAP_NAME_SIZE], folder[1060], request[1140], state[1140];
	char revision[FORGE_FILE_DESCRIPTION_SIZE];
	real_point3d destination;
	char const *path;
	unsigned long group;
	long slot, handle = NONE;
	struct object_datum *object;
	real_euler_angles3d angles;
	posix_ulong size;
	int written;
	boolean changed, campaign;
	extern char *getenv(char const *name);

	if (!configured)
	{
		char const *token = getenv("HALO_SPARK_FORGE_LIVE");
		char const *name = getenv("HALO_SPARK_CAMPAIGN_SCENERY");
		configured = TRUE;
		if (name && *name)
		{
			if (strlen(name) >= sizeof(forge_live_campaign_name))
				return;
			strcpy(forge_live_campaign_name, name);
		}
		if (token && strlen(token) == 32 && strspn(token, "0123456789abcdef") == 32)
			strcpy(forge_live_token, token);
	}
	if (!forge_live_token[0] || ++poll % 6)
		return;
	campaign = forge_live_campaign_name[0] != 0;
	if (!game_in_progress() || (!campaign && (!network_game_forge_hosting() || !forge_live_host())))
	{
		forge_live_handle = NONE;
		return;
	}

	if (campaign)
		handle = forge_live_campaign_object();
	for (slot = 0; !campaign && slot < NUMBEROF(forge_copies); slot++)
		if (forge_layout_copy(forge_copies[slot]))
		{
			if (handle != NONE)
			{
				forge_live_handle = NONE;
				return;
			}
			handle = forge_copies[slot];
		}
	object = campaign ? forge_placeable_object_get(handle) : forge_editable_copy_authorized(handle);
	if (!object || (!campaign && (!(forge_local_host() ? object->object.type == _object_type_scenery :
		TEST_FLAG(_object_mask_vehicle | _object_mask_weapon | _object_mask_equipment, object->object.type)) ||
		cheats_forge_object_physics(handle) != _forge_physics_fixed)) ||
		!forge_layout_pose(handle, object, campaign, &group, &path, &angles) ||
		!forge_hmv_folder(map, folder, TRUE, TRUE))
	{
		forge_live_handle = NONE;
		return;
	}
	snprintf(request, sizeof(request), "%s/spark-%s-in.hmv", folder, forge_live_token);
	snprintf(state, sizeof(state), "%s/spark-%s-out.hmv", folder, forge_live_token);
	if (!posix_mcc_share_path_safe(request) || !posix_mcc_share_path_safe(state))
		return;

	changed = forge_live_changed(handle, object, campaign);
	snprintf(revision, sizeof(revision), "Spark Live %u", forge_live_revision);
	if (changed)
		forge_live_has_request = FALSE;
	if (!changed && posix_gear_read(request, bytes, sizeof(bytes), &size) == 1)
	{
		unsigned int crc = forge_file_crc32(0, bytes, (int)size);
		char why[128] = {0};
		if (forge_live_has_request && forge_live_last_request == crc)
			return;
		/* Suppress repeated diagnostics without evicting the last evaluated
		 * move on malformed input. Reset when the published pose changes. */
		{
			static unsigned int checked_revision, checked_crc;
			static boolean checked;
			if (checked && checked_revision == forge_live_revision && checked_crc == crc)
				return;
			checked_revision = forge_live_revision;
			checked_crc = crc;
			checked = TRUE;
		}
		if (forge_file_decode(bytes, (int)size, map, &layout, why, sizeof(why)) != _forge_file_ok)
		{
			error(_error_log, "Spark Live %u: HMV refused (%s). Export again from current readback.", forge_live_revision, why);
			return;
		}
		if (strcmp(revision, layout.description))
		{
			error(_error_log, "Spark Live %u: stale edit. Refresh the object before moving it.", forge_live_revision);
			return;
		}
		if (layout.record_count != 1 || layout.path_count != 1 ||
			!(campaign ? forge_live_campaign_position(&layout, object, path, &destination) :
		 (forge_hmv_placement_error(&layout, &placement) == 0 &&
		placement.object.definition_index == object->definition_index &&
		placement.object.owner_team_index == object->object.owner_team_index &&
		placement.physics == FORGE_RECORD_PHYSICS_FIXED &&
		dot_product3d(&placement.object.forward, &object->object.forward) > 0.99999f &&
		dot_product3d(&placement.object.up, &object->object.up) > 0.99999f)))
		{
			error(_error_log, "Spark Live %u: move one object. Keep tag, team, rotation and physics unchanged.", forge_live_revision);
			return;
		}
		/* A refused move stays refused if its obstacle is later removed. */
		forge_live_last_request = crc;
		forge_live_has_request = TRUE;
		if (!campaign)
			destination = placement.object.position;
		/* Acknowledge an identical position without displacing the object
		 * or erasing the host's redo history. */
		if (distance_squared3d(&object->object.position, &destination) == 0.f)
			changed = TRUE;
		else if (forge_live_position_clear(handle, object, &destination, campaign))
		{
			if (campaign)
			{
				object_set_position(handle, &destination, NULL, NULL);
				network_coop_note_scenery_move(handle);
				changed = TRUE;
			}
			else if (forge_remember_transform(handle, object, &forge_last_move))
			{
				forge_commit_transform(handle, object, &destination, NULL, NULL);
				changed = TRUE;
			}
			else
				error(_error_log, "Spark Live %u: could not save the original transform. Move cancelled.", forge_live_revision);
		}
		else
			error(_error_log, "Spark Live %u: destination blocked or outside the allowed area. Choose a clear position.", forge_live_revision);
	}
	if (!changed)
		return;
	/* Retry publication after a capture or write failure, even for an edit
	 * within the pose tolerance. Never reapply the outstanding request. */
	forge_live_handle = NONE;
	if (!forge_hmv_capture(&layout, map, campaign ? handle : NONE))
		return;
	snprintf(layout.description, sizeof(layout.description), "Spark Live %u", forge_live_revision + 1);
	written = forge_file_encode(&layout, bytes, sizeof(bytes), NULL);
	if (written <= 0 || !posix_gear_replace(state, bytes, written))
		return;
	forge_live_revision++;
	forge_live_handle = handle;
	forge_live_edit_revision = campaign ? 0 : cheats_forge_edit_revision(handle);
	forge_live_position = object->object.position;
	forge_live_forward = object->object.forward;
	forge_live_up = object->object.up;
}
#endif

boolean cheat_forge_hmv(enum forge_hmv_action action, char const **title, char const **author, short *missing)
{
#ifdef NATIVE_FORGE_SIDECARS
	char map[FORGE_FILE_MAP_NAME_SIZE], folder[1060], path[1100], lock_path[1105];
	char why[96];
	unsigned char *bytes = NULL;
	struct forge_file_layout *layout = NULL;
	struct forge_sidecar_placement *placements = NULL;
	int lock = -1, read, written;
	posix_ulong size;
	boolean success = FALSE;
	struct forge_slot_version current;
	boolean saving = action == _forge_hmv_save;
	boolean saved_file = action != _forge_hmv_load;

	*missing = 0;
	*title = *author = NULL;
	if (!forge_hmv_folder(map, folder, saving, FALSE))
		return FALSE;
	snprintf(path, sizeof(path), "%s/%s", folder, saved_file ? "forerunner.hmv" : "import.hmv");
	if (!posix_mcc_share_path_safe(path))
		return FALSE;
	bytes = malloc(FORGE_FILE_MAXIMUM_SIZE);
	layout = malloc(sizeof(*layout));
	placements = malloc(FORGE_SIDECAR_OBJECTS * sizeof(*placements));
	if (!bytes || !layout || !placements)
		goto done;
	if (saving)
	{
		snprintf(lock_path, sizeof(lock_path), "%s.lock", path);
		lock = posix_gear_lock(lock_path);
		if (lock < 0)
			goto done;
	}
	read = posix_gear_read(path, bytes, FORGE_FILE_MAXIMUM_SIZE, &size);
	if (!read && !saved_file)
	{
		saved_file = TRUE;
		snprintf(path, sizeof(path), "%s/forerunner.hmv", folder);
		if (!posix_mcc_share_path_safe(path))
			goto done;
		read = posix_gear_read(path, bytes, FORGE_FILE_MAXIMUM_SIZE, &size);
	}
	if (read < 0)
		goto done;
	current = forge_slot_fingerprint(bytes, read ? (int)size : 0);
	if (saving && forge_slot_changed(forge_hmv_version, current))
	{
		*missing = _forge_layout_changed;
		goto done;
	}
	if (read)
	{
		if (forge_file_decode(bytes, (int)size, map, layout, why, sizeof(why)) != _forge_file_ok)
		{
			console_warning("Forge layout refused: %s", why);
			goto done;
		}
		*missing = forge_hmv_placement_error(layout, placements);
		if (*missing)
		{
			console_warning("Forge layout requires matching map content and supported placement records.");
			goto done;
		}
	}
	if (saving)
	{
		if (forge_hmv_metadata.credit_unavailable)
		{
			*missing = _forge_layout_credit;
			goto done;
		}
		/* An edited import owns the save slot only after it has written it
		 * or explicitly loaded it. Keep existing legacy saves writable. */
		if (read && !forge_hmv_metadata.owns_save &&
			(forge_hmv_metadata.title[0] || strcmp(layout->title, forge_hmv_title) ||
			strcmp(layout->author, forge_author) || layout->description[0] || layout->date[0]))
			goto done;
		if (forge_hmv_capture(layout, map, NONE))
		{
			written = forge_file_encode(layout, bytes, FORGE_FILE_MAXIMUM_SIZE, NULL);
			success = written > 0 && posix_gear_replace(path, bytes, (posix_ulong)written);
			if (success)
			{
				forge_hmv_version = forge_slot_fingerprint(bytes, written);
				forge_hmv_metadata.owns_save = TRUE;
			}
		}
	}
	else if (read && forge_sidecar_restore(placements, layout->record_count, missing))
	{
		strcpy(forge_hmv_metadata.title, layout->title);
		strcpy(forge_hmv_metadata.author, layout->author);
		strcpy(forge_hmv_metadata.description, layout->description);
		strcpy(forge_hmv_metadata.date, layout->date);
		forge_hmv_metadata.credit_unavailable = FALSE;
		forge_hmv_metadata.owns_save = saved_file;
		if (saved_file)
			forge_hmv_version = current;
		*title = forge_hmv_metadata.title;
		*author = forge_hmv_metadata.author;
		success = TRUE;
	}
done:
	posix_gear_unlock(lock);
	free(placements);
	free(layout);
	free(bytes);
	return success;
#else
	(void)action;
	*title = *author = NULL;
	return FALSE;
#endif
}

/* port: what the map's own scripts set rider_ejection to (TRUE until they
set it, and again with each new map). A client in another's game keeps it,
as Halo PC's clients do, which run the map's scripts too: a map that turns
ejection off (Coldsnap's settings script) would otherwise have its clients
throw their players out of an overturned vehicle the host keeps them in
(cheats_network_client_enforce) */
static boolean cheats_map_rider_ejection = TRUE;
static boolean cheats_map_player_autoaim = TRUE;
static boolean cheats_map_player_magnetism = TRUE;
static boolean cheats_client_applied_rider_ejection;

static void cheats_restore_client_rider_ejection(void)
{
	/* OpenCE cbb69c6950: a client's map rules expire when that map ends.
	   HaloScript restores saved local settings for downloaded maps separately. */
	if (cheats_client_applied_rider_ejection)
	{
		rider_ejection = TRUE;
		player_autoaim_flag = TRUE;
		player_magnetism_flag = TRUE;
		cheats_client_applied_rider_ejection = FALSE;
	}
}

void cheats_map_set_rider_ejection(
	boolean value)
{
	cheats_map_rider_ejection = value;

	return;
}

void cheats_map_set_player_autoaim(boolean value)
{
	cheats_map_player_autoaim = value;
}

void cheats_map_set_player_magnetism(boolean value)
{
	cheats_map_player_magnetism = value;
}

/* port: what the machine draws of the world put back as it draws it for
everyone: nothing seen through walls (wireframe, a drawing mode, the
environment or its parts left out), past fog, or under grass and water;
whether any was other */
static boolean cheats_network_client_rasterizer_enforce(
	void)
{
	boolean changed = FALSE;
	boolean *environment_part;

	if (rasterizer_debug_options.wireframe_enabled || rasterizer_debug_options.drawing_mode != 0 ||
		!rasterizer_debug_options.draw_water || !rasterizer_debug_options.draw_detail_objects ||
		!rasterizer_debug_options.draw_lens_flares || !rasterizer_debug_options.fog_atmospheric_enabled ||
		!rasterizer_debug_options.fog_planar_enabled)
	{
		changed = TRUE;
	}
	rasterizer_debug_options.wireframe_enabled = FALSE;
	rasterizer_debug_options.drawing_mode = 0;
	rasterizer_debug_options.draw_water = TRUE;
	rasterizer_debug_options.draw_detail_objects = TRUE;
	rasterizer_debug_options.draw_lens_flares = TRUE;
	rasterizer_debug_options.fog_atmospheric_enabled = TRUE;
	rasterizer_debug_options.fog_planar_enabled = TRUE;
	/* (the environment and its parts, lightmaps to screen fog, all drawn,
	as rasterizer_frame_begin leaves them from its switch: 2, given) */
	for (environment_part = &rasterizer_debug_options.draw_environment_lightmaps;
		environment_part <= &rasterizer_debug_options.draw_environment_fog_screen;
		environment_part++)
	{
		if (!*environment_part)
			changed = TRUE;
		*environment_part = TRUE;
	}
	if (rasterizer_debug_options.draw_environment != 2)
		changed = TRUE;
	rasterizer_debug_options.draw_environment = 2;

	return changed;
}

/* port: a client in another's game plays by the host's rules: none of its
own cheats, its own game speed or its own changes to how players play, nor
what its drawing shows it that others' does not, set before it joined too
(after, hs_compile_and_evaluate refuses them); each frame and each tick. So
does the host of a public internet game with others in it, unless
network.host_cheats is on (network_game_host_cheats_refused): its cheats
set before (init.txt, a game alone) are put back as the first player
joins */
void cheats_network_client_enforce(
	void)
{
	static struct cheat_globals const none = { 0 };
	boolean changed;
	boolean host = FALSE;

	if (!network_game_distributed_client())
	{
		if (!network_game_host_cheats_refused())
			return;
		host = TRUE;
	}
	changed = csmemcmp(&cheat, &none, sizeof(cheat)) != 0 || rider_ejection != cheats_map_rider_ejection ||
		player_autoaim_flag != cheats_map_player_autoaim || player_magnetism_flag != cheats_map_player_magnetism;
	csmemset(&cheat, 0, sizeof(cheat));
	rider_ejection = cheats_map_rider_ejection;
	if (!host)
		cheats_client_applied_rider_ejection = TRUE;
	player_autoaim_flag = cheats_map_player_autoaim;
	player_magnetism_flag = cheats_map_player_magnetism;
	changed |= game_time_reset_speed();
	changed |= cheats_network_client_rasterizer_enforce();
	if (changed && host)
	{
		console_warning("hosting a public game with other players: cheats, game speed and drawing put back "
			"(network.host_cheats = true allows them, and Online Games shows it)");
		error(_error_log, "hosting a public game with other players: cheats, game speed and drawing put back");
	}
	else if (changed)
	{
		console_warning("playing in another's game: its host's rules (cheats, game speed and drawing put back)");
		error(_error_log, "playing in another's game: cheats, game speed and drawing put back to the host's");
	}

	return;
}

/* port: SPV3's maps take no cheats (Masterz1337, SPV3's lead: they break
its scripts and the game's state). SPV3 mode, or an OpenSauce campaign level
played outside it; never a stock map. The map's own scripts keep theirs:
only what a player types, binds or set before is refused */
boolean cheats_refused_on_map(
	void)
{
	struct scenario *scenario;

	if (spv3_mode_active() || map_kind_is(MAP_KIND_SPV3))
		return TRUE;
	if (!map_kind_is(MAP_KIND_OPENSAUCE))
		return FALSE;
	scenario = global_scenario_try_and_get();
	return scenario && scenario->type == _scenario_type_solo;
}

void cheats_update(
	void)
{
	cheats_network_client_enforce();
	if (cheat.controller_enabled && !cheats_refused_on_map())
	{
		short local_player_index;

		for (local_player_index = local_player_get_next(NONE);
			local_player_index!=NONE;
			local_player_index = local_player_get_next(local_player_index))
		{
			struct gamepad_state const *gamepad = input_get_gamepad_state(local_player_index);

			if (gamepad && gamepad->buttons[_gamepad_binary_button_back]>0)
			{
				short button_index;

				for (button_index = 0; button_index<MAXIMUM_CHEATS; button_index++)
				{
					if (cheat_strings[button_index][0] && gamepad->buttons[button_index]>0)
					{
						director_inhibit_input(local_player_index);

						if (gamepad->buttons[button_index]==1)
						{
							console_printf(FALSE, "%s", cheat_strings[button_index]); /* port: never a format */
							if (!hs_compile_and_evaluate(cheat_strings[button_index]))
								cheat_strings[button_index][0] = 0;
						}
					}
				}
			}
		}
	}

	return;
}

void cheats_load(
	void)
{
	FILE *file = fopen(CHEATS_FILENAME, "r");

	if (file)
	{
		short cheat_index;

		for (cheat_index = 0; cheat_index<MAXIMUM_CHEATS; cheat_index++)
		{
			if (!fgets(cheat_strings[cheat_index], MAXIMUM_CHEAT_LENGTH-1, file))
				break;

			csstrtok(cheat_strings[cheat_index], "\r\n\t;");

			if ((cheat_index==_gamepad_binary_button_back || cheat_index==_gamepad_binary_button_start)
				&& cheat_strings[cheat_index][0])
			{
				cheat_strings[cheat_index][0] = 0;
				error(2, "Cannot execute cheats attached to the back or start button");
			}
		}

		fclose(file);
	}

	return;
}

void cheat_active_camouflage_local_player(
	short local_player_index)
{
	if (local_player_index>=0 && local_player_index<MAXIMUM_LOCAL_PLAYERS)
	{
		long player_index = local_player_get_player_index(local_player_index);

		if (player_index!=NONE)
		{
			struct player_datum *player = player_get(player_index);
			struct unit_datum *unit = unit_get(player->unit_index);

			unit->unit.active_camouflage = 1.0f;
			if (TEST_FLAG(unit->unit.flags, _unit_active_camouflaged_bit))
				unit->unit.flags |= FLAG(_unit_super_camouflaged_bit);
			unit->unit.flags |= FLAG(_unit_active_camouflaged_bit);
		}
	}

	return;
}

static long cheat_player_index(
	void)
{
	struct data_iterator iterator;
	struct player_datum *player;
	long player_index = NONE;

	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator))!=NULL)
	{
		if (player->unit_index!=NONE)
		{
			player_index = iterator.datum_index;
			break;
		}
	}

	return player_index;
}

void cheats_initialize_for_new_map(
	void)
{
	cheats_restore_client_rider_ejection();
	/* port: (the new map's scripts set their own) */
	cheats_map_rider_ejection = TRUE;
	cheats_map_player_autoaim = TRUE;
	cheats_map_player_magnetism = TRUE;
	/* port: (each game's console objects counted anew) */
	cheats_console_objects_made = 0;
	cheats_console_objects_refusal_logged = FALSE;
	cheats_load();

	return;
}

void cheat_teleport_to_camera(
	void)
{
	short local_player_index = local_player_get_next(NONE);
	long player_index;
	struct player_datum const *player;
	struct observer_result const *result;
	long object_index;

	if (local_player_index == NONE) return;
	player_index = local_player_get_player_index(local_player_index);
	if (player_index == NONE) return;
	player = player_get(player_index);
	if (player->unit_index == NONE) return;

	result = observer_get_camera(local_player_index);
	match_assert("c:\\halo\\SOURCE\\game\\cheats.c", 256, result);
	if (result->location.cluster_index == NONE)
	{
		terminal_printf(global_real_argb_orange, "Camera is outside BSP... cannot initiate teleportation...");
		return;
	}

	object_index = unit_get(player->unit_index)->object.parent_object_index;
	if (object_index == NONE)
		object_index = player->unit_index;
	object_set_position(object_index, &result->position, NULL, NULL);
}

void cheat_active_camouflage(
	void)
{
	long player_index = cheat_player_index();

	if (player_index!=NONE)
	{
		struct player_datum *player = player_get(player_index);
		struct unit_datum *unit = unit_get(player->unit_index);

		unit->unit.active_camouflage = 1.0f;
		if (TEST_FLAG(unit->unit.flags, _unit_active_camouflaged_bit))
			unit->unit.flags |= FLAG(_unit_super_camouflaged_bit);
		unit->unit.flags |= FLAG(_unit_active_camouflaged_bit);
	}

	return;
}

static void cheat_objects(
	struct tag_reference *references,
	short reference_count)
{
	long player_index = cheat_player_index();

	if (player_index!=NONE)
	{
		struct player_datum *player = player_get(player_index);
		struct unit_datum *unit = unit_get(player->unit_index);
		real_point3d origin;
		real_vector3d forward, up;
		short reference_index;

		object_get_origin(player->unit_index, &origin);
		object_get_orientation(player->unit_index, &forward, &up);

		for (reference_index = 0; reference_index<reference_count; reference_index++)
		{
			if (references[reference_index].index!=NONE)
			{
				struct object_placement_data data;
				real angle_separation = CEILING(2*_pi/reference_count, _pi/8);
				real angle = arctangent(forward.i, forward.j)+
					(reference_index-reference_count/2)*angle_separation;

				/* port: a network game's host makes no flag or ball (a weapon
				that must be readied): those belong to the game engine, and
				clients refuse one it does not own. Found in chester's GulchCE. */
				if (game_connection() == _game_connection_network_server &&
					object_definition_get(references[reference_index].index)->object.type == _object_type_weapon &&
					TEST_FLAG(weapon_definition_get(references[reference_index].index)->weapon.flags,
						_weapon_must_be_readied_bit))
				{
					continue;
				}

				object_placement_data_new(&data, references[reference_index].index, NONE);

				data.position.x = cosine(angle)*1.5f+origin.x;
				data.position.y = sine(angle)*1.5f+origin.y;
				data.position.z = origin.z+0.8f;
				data.forward = forward;
				data.up = up;

				/* port: a network game's host, no more than its quota */
				if (!cheats_console_object_allowed())
					break;
				cheats_console_object_made(object_new(&data));
			}
		}
	}

	return;
}

/* port: a block's references (the map's count and address): none from a
block with no count or no address, and no more than a short counts (the
count was cast to one, and wrapped) */
static void cheat_objects_from_block(
	struct tag_block const *block)
{
	if (block->count > 0 && block->address)
	{
		cheat_objects(
			XBOX_POINTER(struct tag_reference, block->address),
			(short)MIN(block->count, SHORT_MAX));
	}

	return;
}

/* port: SPV3's maps list no weapons in their globals, so the cheat takes their
first weapon tags, and SPV3 puts a trap for it among them: a weapon that blows
up as it is made, with an explosion 900 units across that kills the player and
throws the body out of the world. The console refuses the cheat on SPV3's
maps now (cheats_refused_on_map); should it run anyway, it is handed out as
on Halo PC (the dead camera copes: dead_camera.c), and SPV3 mode logs it. */
static boolean cheat_weapon_is_spv3_trap(
	long tag_index)
{
	struct item_definition const *definition;
	char const *effect_name;

	if (!spv3_mode_active())
		return FALSE;
	definition = item_definition_get(tag_index);
	if (definition->item.detonation_effect.index == NONE)
		return FALSE;
	effect_name = tag_get_name(definition->item.detonation_effect.index);

	return effect_name && !csstrcmp(effect_name, "cmt\\globals\\spv3\\cheat_all_weapons\\crash");
}

void cheat_all_weapons(
	void)
{
	struct game_globals *globals = scenario_get_game_globals();

	if (TAG_BLOCK_TRY_AND_GET_ELEMENT(&globals->weapon_list, 0, struct tag_reference))
	{
		cheat_objects_from_block(&globals->weapon_list);
	}
	else
	{
		struct tag_reference references[MAXIMUM_CHEATS];
		struct tag_iterator iterator;
		long tag_index;
		short reference_count = 0;

		tag_iterator_new(&iterator, WEAPON_DEFINITION_TAG);
		for (tag_index = tag_iterator_next(&iterator);
			tag_index!=NONE && reference_count<NUMBEROF(references);
			tag_index = tag_iterator_next(&iterator))
		{
			if (cheat_weapon_is_spv3_trap(tag_index))
				spv3_mode_log("cheat_all_weapons: SPV3's trap for the cheat fires (%s explodes as it is made)", tag_get_name(tag_index));
			references[reference_count].index = tag_index;
			reference_count++;
		}

		cheat_objects(references, reference_count);
	}

	return;
}

void cheat_all_powerups(
	void)
{
	struct game_globals *globals = scenario_get_game_globals();

	cheat_objects_from_block(&globals->cheat_powerups);

	return;
}

void cheat_all_vehicles(
	void)
{
	struct game_globals *globals = scenario_get_game_globals();

	/* port: a block with an address, too */
	if (globals->multiplayer_information.count > 0 && globals->multiplayer_information.address)
	{
		cheat_objects_from_block(
			&TAG_BLOCK_GET_ELEMENT(&globals->multiplayer_information, 0,
				struct game_globals_multiplayer_information)->vehicles);
	}

	return;
}

#ifdef HALO_CUSTOM_EDITION
/* port: Halo PC's cheat_spawn_warthog (haloce.exe 1.0.10): the first of the
vehicles cheat_all_vehicles drops (the globals' multiplayer information's)
whose tag's name has "warthog" in it, dropped by the player; none when the
list has none */
void cheat_spawn_warthog(
	void)
{
	struct game_globals *globals = scenario_get_game_globals();
	struct tag_block const *vehicles;
	long index;

	if (globals->multiplayer_information.count <= 0 || !globals->multiplayer_information.address)
		return;
	vehicles = &TAG_BLOCK_GET_ELEMENT(&globals->multiplayer_information, 0,
		struct game_globals_multiplayer_information)->vehicles;
	if (vehicles->count <= 0 || !vehicles->address)
		return;
	for (index = 0; index < vehicles->count; index++)
	{
		struct tag_reference *reference = XBOX_POINTER(struct tag_reference, vehicles->address) + index;
		char const *name = reference->index != NONE ? tag_get_name(reference->index) : NULL;

		if (name && strstr(name, "warthog"))
		{
			cheat_objects(reference, 1);
			break;
		}
	}

	return;
}
#endif
