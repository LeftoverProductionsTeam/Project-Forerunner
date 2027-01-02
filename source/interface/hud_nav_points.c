/*
HUD_NAV_POINTS.C

symbols in this file:
000C5240 0080:
	_find_nav_point (0000)
000C52C0 0070:
	_get_nav_point_datum (0000)
000C5330 0040:
	_hud_initialize_nav_points (0000)
000C5370 0020:
	_hud_initialize_nav_points_for_new_map (0000)
000C5390 0010:
	_hud_dispose_nav_points_from_old_map (0000)
000C53A0 0010:
	_hud_dispose_nav_points (0000)
000C53B0 00f0:
	_code_000c53b0 (0000)
000C54A0 0020:
	_hud_activate_nav_point_with_game_engine_flag (0000)
000C54C0 0020:
	_hud_activate_nav_point_with_flag (0000)
000C54E0 0020:
	_hud_activate_nav_point_with_object (0000)
000C5500 0070:
	_code_000c5500 (0000)
000C5570 0030:
	_hud_activate_team_nav_point_with_game_engine_flag (0000)
000C55A0 0030:
	_hud_activate_team_nav_point_with_flag (0000)
000C55D0 0030:
	_hud_activate_team_nav_point_with_object (0000)
000C5600 0070:
	_code_000c5600 (0000)
000C5670 0030:
	_hud_activate_global_nav_point_with_game_engine_flag (0000)
000C56A0 0070:
	_code_000c56a0 (0000)
000C5710 0020:
	_hud_deactivate_nav_point_with_game_engine_flag (0000)
000C5730 0020:
	_hud_deactivate_nav_point_with_flag (0000)
000C5750 0020:
	_hud_deactivate_nav_point_with_object (0000)
000C5770 0060:
	_code_000c5770 (0000)
000C57D0 0020:
	_hud_deactivate_team_nav_point_with_flag (0000)
000C57F0 0020:
	_hud_deactivate_team_nav_point_with_object (0000)
000C5810 0030:
	_hud_unit_activate_nav_point_with_flag (0000)
000C5840 0030:
	_hud_unit_activate_nav_point_with_object (0000)
000C5870 0030:
	_hud_unit_deactivate_nav_point_with_flag (0000)
000C58A0 0030:
	_hud_unit_deactivate_nav_point_with_object (0000)
000C58D0 0110:
	_hud_get_nav_point_render_type (0000)
000C59E0 0660:
	_custom_render_nav_point (0000)
000C6040 0190:
	_hud_render_nav_points (0000)
000C61D0 0230:
	_code_000c61d0 (0000)
000C6400 0030:
	_hud_update_nav_points (0000)
00270134 0019:
	??_C@_0BJ@MJDIOPPI@could?5not?5find?5nav?5point?$AA@ (0000)
00270150 000f:
	??_C@_0P@MOLLEBG@nav_point_data?$AA@ (0000)
00270160 004a:
	??_C@_0EK@HLGJFFJP@local_player_index?$DO?$DN0?$CG?$CGlocal_pla@ (0000)
002701AC 002a:
	??_C@_0CK@OOCBMBAL@c?3?2halo?2SOURCE?2interface?2hud_nav@ (0000)
002701D8 000f:
	??_C@_0P@FGJPNLAM@hud?5nav?5points?$AA@ (0000)
002701E8 0020:
	??_C@_0CA@LFILMGD@Could?5not?5add?5another?5nav?5point?$AA@ (0000)
00270208 0008:
	__real@4010000000000000 (0000)
00270210 0008:
	__real@4024000000000000 (0000)
00270218 0004:
	__real@3f28f5c3 (0000)
0027021C 0004:
	__real@3ea8f5c3 (0000)
00270220 0004:
	__real@4043126f (0000)
00270224 0014:
	??_C@_0BE@OJIBABCH@waypoint_type?$CB?$DNNONE?$AA@ (0000)
00270238 0008:
	__real@3fe6666666666666 (0000)
00453ABC 0004:
	_nav_point_data (0000)
*/

/* ---------- headers */

#include "mcc_hud_draw.h" /* port: port/linux/game/mcc_hud_draw.c */
#include "cseries/cseries.h"
#include "cseries/errors.h"
#include "game_state.h"
#include "game/game_engine.h"
#include "game/players.h"
#include "networking/network_connection.h"
#include "memory/data.h"
#include "physics/collisions.h"
#include "physics/collision_usage.h"
#include "math/integer_math.h"
#include "math/real_math.h"
#include "bitmaps/bitmap_group.h"
#include "bitmaps/bitmap_utilities.h"
#include "cache/texture_cache.h"
#include "tag_files/tag_groups.h"
#include "interface/hud.h"
#include "crc.h"
#include "interface/hud_definitions.h"
#include "bitmaps/bitmap_color_conversion.h"
#include "interface/hud_draw.h"
#ifdef HALO_OPENXR
#include "vr_render.h"
#endif
#include "objects/object_types.h"
#include "render/render.h"
#include "render/render_cameras_internal.h"
#include "scenario/scenario.h"
#include "scenario/scenario_definitions.h"
#include "units/units.h"
#ifdef HALO_64BIT
#include "cseries/errors.h"
#endif
#include "network_coop.h" /* port: port/linux/game/network_coop.c */
#include "mcc_campaign.h" /* port: port/linux/game/mcc_campaign.c */
#include "extraction.h" /* port: native living-incapacitation guidance */

/* ---------- constants */

enum
{
	_hud_nav_point_type_flag,
	_hud_nav_point_type_object,
	_hud_nav_point_type_game_engine_flag
};

enum waypoint_type
{
	_waypoint_on_screen,
	_waypoint_off_screen,
	_waypoint_occluded,
	NUMBER_OF_WAYPOINT_TYPES
};

enum hud_waypoint_arrow_flags
{
	_hud_waypoint_dont_rotate_offscreen_bit,
	NUMBER_OF_HUD_WAYPOINT_ARROW_FLAGS
};

enum hud_number_show_flags
{
	_hud_number_show_all_leading_zeros_bit,
	_hud_number_show_only_when_zoomed_bit,
	_hud_number_show_trailing_m_bit,
	NUMBER_OF_HUD_NUMBER_SHOW_FLAGS
};

/* ---------- structures */

struct number_hud_element_definition
{
	struct hud_placement_definition placement;
	struct hud_color_definition colors;
	byte digits;
	byte number_flags;
	byte fractional_digits;
	byte pad;
	long unused[3];
};

struct hud_waypoint_arrow
{
	char name[0x20];
	long unused0[2];
	unsigned long color;
	real opacity;
	real fade;
	short sequence_indices[3];
	short pad;
	long unused1[4];
	unsigned long flags;
	long unused2[6];
};

struct hud_nav_point_datum
{
	short nav_index;
	short type : 4;
	short screen_type : 4;
	float z_offset;
	long reference_index;
};

struct hud_nav_point_player_datum
{
	struct hud_nav_point_datum nav_points[HALO_PORT_MAXIMUM_NAV_POINTS];
};

struct hud_nav_object_datum
{
	byte unused[0xB6];
	word damage_flags;
};

#define hud_nav_object_try_and_get(object_index) \
	((struct hud_nav_object_datum *)object_try_and_get_and_verify_type((object_index), _object_mask_all))

/* ---------- prototypes */

static void hud_update_nav_point_local_player(
	short local_player_index);

/* ---------- globals */
#ifdef HALO_64BIT

extern struct hud_globals_definition *hud_globals;
#endif

#ifdef HALO_XBOX_CONSOLE
static struct hud_nav_point_player_datum *nav_point_saved;
#define nav_point_data nav_point_saved
#else
/* Keep the stock four slots per viewer in the original allocation. Moving
later allocations would invalidate existing campaign checkpoints. Only the
additional markers use the free prefix of the PC checkpoint's GPU arena. */
struct hud_nav_point_legacy
{
	struct hud_nav_point_datum nav_points[MAXIMUM_NUMBER_OF_NAV_POINTS];
};

#define HUD_NAV_EXTENSION_SIGNATURE 0x3150564eUL
struct hud_nav_point_extension
{
	unsigned long signature;
	unsigned long bytes;
	unsigned long checksum;
	struct hud_nav_point_datum extra[MAXIMUM_NUMBER_OF_LOCAL_PLAYERS][HALO_PORT_MAXIMUM_NAV_POINTS - MAXIMUM_NUMBER_OF_NAV_POINTS];
};

static struct hud_nav_point_legacy *nav_point_saved;
static struct hud_nav_point_player_datum nav_point_data[MAXIMUM_NUMBER_OF_LOCAL_PLAYERS];

static unsigned long hud_nav_points_checksum(struct hud_nav_point_extension const *extension)
{
	unsigned long checksum;
	crc_new(&checksum);
	crc_checksum_buffer(&checksum, extension->extra, sizeof(extension->extra));
	return checksum;
}

unsigned long hud_nav_points_storage_size(void)
{
	return sizeof(struct hud_nav_point_extension);
}

boolean hud_nav_points_capture(void *storage, unsigned long available)
{
	struct hud_nav_point_extension *extension = storage;
	short player;

	if (!nav_point_saved)
		return FALSE;
	if (!extension || available < sizeof(*extension))
	{
		short i;
		for (player = 0; player < MAXIMUM_NUMBER_OF_LOCAL_PLAYERS; player++)
			for (i = MAXIMUM_NUMBER_OF_NAV_POINTS; i < HALO_PORT_MAXIMUM_NAV_POINTS; i++)
				if (nav_point_data[player].nav_points[i].type != NONE)
				{
					error(_error_silent, "checkpoint too small for active HUD nav points");
					return FALSE;
				}
		extension = NULL;
	}
	for (player = 0; player < MAXIMUM_NUMBER_OF_LOCAL_PLAYERS; player++)
	{
		struct hud_nav_point_datum *points = nav_point_data[player].nav_points;
		csmemcpy(nav_point_saved[player].nav_points, points, sizeof(nav_point_saved[player]));
		if (extension)
			csmemcpy(extension->extra[player], points + MAXIMUM_NUMBER_OF_NAV_POINTS, sizeof(extension->extra[player]));
	}
	if (extension)
	{
		extension->signature = HUD_NAV_EXTENSION_SIGNATURE;
		extension->bytes = sizeof(*extension);
		extension->checksum = hud_nav_points_checksum(extension);
	}
	return TRUE;
}

void hud_nav_points_restore(void const *storage, unsigned long available)
{
	struct hud_nav_point_extension const *extension = storage;
	short player;

	csmemset(nav_point_data, NONE, sizeof(nav_point_data));
	if (!nav_point_saved)
		return;
	if (!extension || available < sizeof(*extension) || extension->signature != HUD_NAV_EXTENSION_SIGNATURE)
		extension = NULL;
	else if (extension->bytes != sizeof(*extension) || extension->checksum != hud_nav_points_checksum(extension))
	{
		error(_error_silent, "ignoring damaged HUD nav point extension");
		extension = NULL;
	}
	for (player = 0; player < MAXIMUM_NUMBER_OF_LOCAL_PLAYERS; player++)
	{
		struct hud_nav_point_datum *points = nav_point_data[player].nav_points;
		csmemcpy(points, nav_point_saved[player].nav_points, sizeof(nav_point_saved[player]));
		if (extension)
			csmemcpy(points + MAXIMUM_NUMBER_OF_NAV_POINTS, extension->extra[player], sizeof(extension->extra[player]));
	}
}
#endif

/* ---------- private code */

short hud_nav_point_index(
	char const *name)
{
	short nav_index = NONE;

	if (hud_globals)
	{
		short index;

		for (index = 0; index<hud_globals->waypoint.arrows.count; index++)
		{
			struct hud_waypoint_arrow *arrow = TAG_BLOCK_GET_ELEMENT(
				&hud_globals->waypoint.arrows, index, struct hud_waypoint_arrow);

			if (!_stricmp(name, arrow->name))
			{
				nav_index = index;
				break;
			}
		}
	}

	return nav_index;
}

short find_nav_point(
	char const *name)
{
	/* port: its search is hud_nav_point_index's */
	short nav_index = hud_nav_point_index(name);

	if (nav_index==NONE)
	{
		error(2, "could not find nav point");
	}

	return nav_index;
}

#ifdef HALO_GAME_BROWSER
/* port: a waypoint arrow's color (its tag's), for a game type's HUD to show
a team in its arrows' colors (game_engine_bomb.c); FALSE for none */
boolean hud_nav_point_color(
	char const *name,
	unsigned long *color)
{
	short index;

	for (index = 0; hud_globals && index < hud_globals->waypoint.arrows.count; index++)
	{
		struct hud_waypoint_arrow *arrow = TAG_BLOCK_GET_ELEMENT(
			&hud_globals->waypoint.arrows, index, struct hud_waypoint_arrow);

		if (!_stricmp(name, arrow->name))
		{
			*color = arrow->color | 0xFF000000;
			return TRUE;
		}
	}
	return FALSE;
}
#endif

struct hud_nav_point_player_datum *get_nav_point_datum(
	short local_player_index)
{
	match_assert("c:\\halo\\SOURCE\\interface\\hud_nav_points.c", 95, local_player_index>=0&&local_player_index<MAXIMUM_NUMBER_OF_LOCAL_PLAYERS);
	match_assert("c:\\halo\\SOURCE\\interface\\hud_nav_points.c", 96, nav_point_saved);

	return &nav_point_data[local_player_index];
}

static void hud_activate_nav_point(
	short nav_index,
	long player_index,
	short type,
	long reference_index,
	float vertical_offset)
{
	if (player_index!=NONE)
	{
		short local_player_index = player_get(player_index)->local_player_index;

		if (local_player_index>=0 && local_player_index<MAXIMUM_NUMBER_OF_LOCAL_PLAYERS &&
			reference_index!=NONE && nav_index!=NONE)
		{
			struct hud_nav_point_player_datum *datum = get_nav_point_datum(local_player_index);
			short empty_index = NONE;
			short index;

			for (index = 0; index<HALO_PORT_MAXIMUM_NAV_POINTS; index++)
			{
				struct hud_nav_point_datum *nav_point = &datum->nav_points[index];

				if (nav_point->type==type && nav_point->reference_index==reference_index)
				{
					nav_point->nav_index = nav_index;
					nav_point->z_offset = vertical_offset;

					return;
				}

				/* Keep the stock 3..0 selection order before using extra slots.
				Continue looking for an existing marker even after finding a hole. */
				if (nav_point->type==NONE && (empty_index==NONE || index<MAXIMUM_NUMBER_OF_NAV_POINTS))
					empty_index = index;
			}

			if (empty_index!=NONE)
			{
				struct hud_nav_point_datum *nav_point = &datum->nav_points[empty_index];

				nav_point->type = type;
				nav_point->screen_type = NONE;
				nav_point->reference_index = reference_index;
				nav_point->nav_index = nav_index;
				nav_point->z_offset = vertical_offset;
			}
			else
			{
				error(2, "Could not add another nav point");
			}
		}
	}

	return;
}

static void hud_activate_team_nav_point(
	short nav_index,
	short team_index,
	short type,
	long reference_index,
	float vertical_offset)
{
	struct data_iterator player_iterator;
	struct player_datum *player;

	data_iterator_new(&player_iterator, player_data);

	while ((player = data_iterator_next(&player_iterator))!=NULL)
	{
		if (player->local_player_index!=NONE && team_index==player->team_index)
		{
			hud_activate_nav_point(nav_index, player_iterator.datum_index, type,
				reference_index, vertical_offset);
		}
	}

	return;
}

static void hud_activate_global_nav_point(
	short nav_index,
	short type,
	short reference_index,
	float vertical_offset)
{
	struct data_iterator player_iterator;
	struct player_datum *player;

	data_iterator_new(&player_iterator, player_data);

	while ((player = data_iterator_next(&player_iterator))!=NULL)
	{
		if (player->local_player_index!=NONE)
		{
			hud_activate_nav_point(nav_index, player_iterator.datum_index, type,
				reference_index, vertical_offset);
		}
	}

	return;
}

static void hud_deactivate_nav_point(
	long player_index,
	short type,
	long reference_index)
{
	if (player_index!=NONE)
	{
		short local_player_index = player_get(player_index)->local_player_index;

		if (local_player_index>=0 && local_player_index<MAXIMUM_NUMBER_OF_LOCAL_PLAYERS &&
			reference_index!=NONE)
		{
			struct hud_nav_point_player_datum *datum = get_nav_point_datum(local_player_index);
			short index;

			for (index = 0; index<HALO_PORT_MAXIMUM_NAV_POINTS; index++)
			{
				struct hud_nav_point_datum *nav_point = &datum->nav_points[index];

				if (nav_point->type==type && nav_point->reference_index==reference_index)
				{
					nav_point->type = NONE;
					nav_point->reference_index = NONE;
					nav_point->nav_index = NONE;

					break;
				}
			}
		}
	}

	return;
}

static void hud_deactivate_team_nav_point(
	short team_index,
	short type,
	long reference_index)
{
	struct data_iterator player_iterator;
	struct player_datum *player;

	data_iterator_new(&player_iterator, player_data);

	while ((player = data_iterator_next(&player_iterator))!=NULL)
	{
		if (player->local_player_index!=NONE && team_index==player->team_index)
		{
			hud_deactivate_nav_point(player_iterator.datum_index, type, reference_index);
		}
	}

	return;
}

/* ---------- public code */

void hud_initialize_nav_points(
	void)
{
	nav_point_saved = game_state_malloc("hud nav points", NULL, sizeof(*nav_point_saved) * MAXIMUM_NUMBER_OF_LOCAL_PLAYERS);
	match_assert("c:\\halo\\SOURCE\\interface\\hud_nav_points.c", 106, nav_point_saved);

	return;
}

void hud_initialize_nav_points_for_new_map(
	void)
{
	csmemset(nav_point_saved, NONE, sizeof(*nav_point_saved) * MAXIMUM_NUMBER_OF_LOCAL_PLAYERS);
#ifndef HALO_XBOX_CONSOLE
	csmemset(nav_point_data, NONE, sizeof(nav_point_data));
#endif

	return;
}

void hud_dispose_nav_points_from_old_map(
	void)
{
	return;
}

/* port: network_coop.c rebuilds only this viewer's retained authored markers. */
void hud_clear_player_nav_points(long player_index)
{
	struct player_datum *player = player_try_and_get(player_index);
	if (player && player->local_player_index >= 0 && player->local_player_index < MAXIMUM_NUMBER_OF_LOCAL_PLAYERS)
	{
		struct hud_nav_point_player_datum *datum = get_nav_point_datum(player->local_player_index);
		csmemset(datum, NONE, sizeof(*datum));
	}
}

void hud_dispose_nav_points(
	void)
{
	return;
}

void hud_activate_nav_point_with_game_engine_flag(
	short nav_index,
	long player_index,
	short flag_index,
	float vertical_offset)
{
	hud_activate_nav_point(nav_index, player_index, _hud_nav_point_type_game_engine_flag, flag_index, vertical_offset);

	return;
}

void hud_activate_nav_point_with_flag(
	short nav_index,
	long player_index,
	short flag_index,
	float vertical_offset)
{
	hud_activate_nav_point(nav_index, player_index, _hud_nav_point_type_flag, flag_index, vertical_offset);

	return;
}

void hud_activate_nav_point_with_object(
	short nav_index,
	long player_index,
	long object_index,
	float vertical_offset)
{
	hud_activate_nav_point(nav_index, player_index, _hud_nav_point_type_object, object_index, vertical_offset);

	return;
}

void hud_activate_team_nav_point_with_game_engine_flag(
	short nav_index,
	short team_index,
	short flag_index,
	float vertical_offset)
{
	hud_activate_team_nav_point(nav_index, team_index, _hud_nav_point_type_game_engine_flag, flag_index, vertical_offset);

	return;
}

void hud_activate_team_nav_point_with_flag(
	short nav_index,
	short team_index,
	short flag_index,
	float vertical_offset)
{
	network_coop_note_nav_point(_coop_nav_point_team_flag, nav_index, team_index, flag_index, vertical_offset);
	hud_activate_team_nav_point(nav_index, team_index, _hud_nav_point_type_flag, flag_index, vertical_offset);

	return;
}

void hud_activate_team_nav_point_with_object(
	short nav_index,
	short team_index,
	long object_index,
	float vertical_offset)
{
	network_coop_note_nav_point(_coop_nav_point_team_object, nav_index, team_index, object_index, vertical_offset);
	hud_activate_team_nav_point(nav_index, team_index, _hud_nav_point_type_object, object_index, vertical_offset);

	return;
}

void hud_activate_global_nav_point_with_game_engine_flag(
	short nav_index,
	short flag_index,
	float vertical_offset)
{
	hud_activate_global_nav_point(nav_index, _hud_nav_point_type_game_engine_flag, flag_index, vertical_offset);

	return;
}

void hud_deactivate_nav_point_with_game_engine_flag(
	long player_unit_index,
	short flag_index)
{
	hud_deactivate_nav_point(player_unit_index, _hud_nav_point_type_game_engine_flag, flag_index);

	return;
}

void hud_deactivate_nav_point_with_flag(
	long player_unit_index,
	short flag_index)
{
	hud_deactivate_nav_point(player_unit_index, _hud_nav_point_type_flag, flag_index);

	return;
}

void hud_deactivate_nav_point_with_object(
	long player_unit_index,
	long object_index)
{
	hud_deactivate_nav_point(player_unit_index, _hud_nav_point_type_object, object_index);

	return;
}

void hud_deactivate_team_nav_point_with_flag(
	short team_index,
	short flag_index)
{
	network_coop_note_nav_point(_coop_nav_point_team_flag, NONE, team_index, flag_index, 0.0f);
	hud_deactivate_team_nav_point(team_index, _hud_nav_point_type_flag, flag_index);

	return;
}

void hud_deactivate_team_nav_point_with_object(
	short team_index,
	long object_index)
{
	network_coop_note_nav_point(_coop_nav_point_team_object, NONE, team_index, object_index, 0.0f);
	hud_deactivate_team_nav_point(team_index, _hud_nav_point_type_object, object_index);

	return;
}

void hud_unit_activate_nav_point_with_flag(
	short nav_index,
	long unit_index,
	short flag_index,
	float vertical_offset)
{
	long player_index = player_index_from_unit_index(unit_index);

	network_coop_note_nav_point(_coop_nav_point_unit_flag, nav_index, unit_index, flag_index, vertical_offset);
	if (player_index!=NONE)
	{
		hud_activate_nav_point(nav_index, player_index, _hud_nav_point_type_flag, flag_index, vertical_offset);
	}

	return;
}

void hud_unit_activate_nav_point_with_object(
	short nav_index,
	long unit_index,
	long object_index,
	float vertical_offset)
{
	long player_index = player_index_from_unit_index(unit_index);

	network_coop_note_nav_point(_coop_nav_point_unit_object, nav_index, unit_index, object_index, vertical_offset);
	if (player_index!=NONE)
	{
		hud_activate_nav_point(nav_index, player_index, _hud_nav_point_type_object, object_index, vertical_offset);
	}

	return;
}

void hud_unit_deactivate_nav_point_with_flag(
	long unit_index,
	short flag_index)
{
	long player_index = player_index_from_unit_index(unit_index);

	network_coop_note_nav_point(_coop_nav_point_unit_flag, NONE, unit_index, flag_index, 0.0f);
	if (player_index!=NONE)
	{
		hud_deactivate_nav_point(player_index, _hud_nav_point_type_flag, flag_index);
	}

	return;
}

void hud_unit_deactivate_nav_point_with_object(
	long unit_index,
	long object_index)
{
	long player_index = player_index_from_unit_index(unit_index);

	network_coop_note_nav_point(_coop_nav_point_unit_object, NONE, unit_index, object_index, 0.0f);
	if (player_index!=NONE)
	{
		hud_deactivate_nav_point(player_index, _hud_nav_point_type_object, object_index);
	}

	return;
}

short hud_get_nav_point_render_type(
	short local_player_index,
	real_point3d const *head,
	real_point3d const *position,
	long reference_object_index)
{
	struct collision_result result;
	real_vector3d vector;
	long player_unit_index;
	short render_type;

	match_assert("c:\\halo\\SOURCE\\interface\\hud_nav_points.c", 510, global_current_collision_user_depth < MAXIMUM_COLLISION_USER_STACK_DEPTH);
	global_current_collision_users[global_current_collision_user_depth++] = 20;

	player_unit_index = local_player_get_player_index(local_player_index)==NONE ?
		NONE :
		player_get(local_player_get_player_index(local_player_index))->unit_index;

	vector.i = position->x-head->x;
	vector.j = position->y-head->y;
	vector.k = position->z-head->z;

	if (collision_test_vector(_collision_test_for_line_of_sight_flags, head, &vector,
			player_unit_index, &result) &&
		(result.type!=3 || result.object_index!=reference_object_index))
	{
		render_type = 2;
	}
	else
	{
		render_type = 0;
	}

	match_assert("c:\\halo\\SOURCE\\interface\\hud_nav_points.c", 528, global_current_collision_user_depth > 1);
	--global_current_collision_user_depth;

	return render_type;
}

/* port: a nav point's arrow and its sprite for a view: the arrow's own, or,
when it has none for that view, the fallback's (its sprite, bounds and
style together); NULL for neither */
static struct hud_waypoint_arrow *hud_nav_point_arrow(
	short nav_index,
	short waypoint_type,
	char const *fallback_name,
	struct bitmap_data const **bitmap,
	real_rectangle2d const **clip)
{
	long bitmap_group_index = hud_globals->waypoint.arrow_bitmap.index;

	while (nav_index >= 0 && nav_index < hud_globals->waypoint.arrows.count)
	{
		struct hud_waypoint_arrow *arrow = TAG_BLOCK_GET_ELEMENT(
			&hud_globals->waypoint.arrows, nav_index, struct hud_waypoint_arrow);

		*bitmap = NULL;
		*clip = NULL;
		hud_retrieve_bitmap_and_bounding_rect(bitmap_group_index, arrow->sequence_indices[waypoint_type], 0, bitmap, clip);
		if (*bitmap && *clip)
			return arrow;
		if (!fallback_name)
			break;
		nav_index = hud_nav_point_index(fallback_name);
		fallback_name = NULL;
	}
	return NULL;
}

void custom_render_nav_point(
	short local_player_index,
	real_point3d const *position,
	short nav_index,
	short waypoint_type)
{
	/* port: a goal's with an arrow in every view, its own alone */
	hud_render_nav_point(local_player_index, position, nav_index, waypoint_type, FALSE, NULL);
}

void hud_render_nav_point(
	short local_player_index,
	real_point3d const *position_pointer,
	short nav_index,
	short waypoint_type,
	boolean in_view_only,
	char const *fallback_name)
{
	long return_eip = get_return_eip();
	long stack_buffer[STACK_BUFFER_LENGTH];
	struct hud_waypoint_arrow *arrow;
	real_point3d position;
	real distance;
	real scale;
	real_point2d screen_position;
	real a, b, ab, bx, ay;
	real theta;

	memset(stack_buffer, 0x62, sizeof(stack_buffer));
	arrow = TAG_BLOCK_GET_ELEMENT(&hud_globals->waypoint.arrows, nav_index, struct hud_waypoint_arrow);
	position = *position_pointer;

	{
		real_point3d cam_pos;

		unit_get_camera_position(local_player_get_player_index(local_player_index) == NONE ? NONE : player_get(local_player_get_player_index(local_player_index))->unit_index, &cam_pos);
		distance = distance3d(&cam_pos, position_pointer);
	}

	if (distance > 15.f)
	{
		scale = 0.5f;
	}
	else
	{
		scale = (real)pow(1.f - distance / 15.f, 0.7) + 0.5f;
	}
#ifdef HALO_CUSTOM_EDITION
	scale *= hud_bitmap_group_scale(hud_globals->waypoint.arrow_bitmap.index);
#endif

	matrix4x3_transform_point(&render.frustum.world_to_view, &position, &position);
	if (waypoint_type == _waypoint_off_screen || !render_camera_view_to_screen(&render.camera, &render.frustum, &position, &screen_position))
	{
		screen_position.x = position.x;
		screen_position.y = -position.y;
		waypoint_type = _waypoint_off_screen;
	}
	else
	{
		screen_position.x -= render.camera.viewport_bounds.x0 + (render.camera.viewport_bounds.x1 - render.camera.viewport_bounds.x0) / 2;
		screen_position.y -= render.camera.viewport_bounds.y0 + (render.camera.viewport_bounds.y1 - render.camera.viewport_bounds.y0) / 2;
	}

	a = ((render.camera.window_bounds.x1 - render.camera.window_bounds.x0) - (hud_globals->waypoint.right_offset + hud_globals->waypoint.left_offset)) / 2.f;
	b = ((render.camera.window_bounds.y1 - render.camera.window_bounds.y0) - (hud_globals->waypoint.bottom_offset + hud_globals->waypoint.top_offset)) / 2.f;
	ab = a * b;
	bx = b * screen_position.x;
	ay = a * screen_position.y;
	real edge_theta = 0.0f;
	theta = 0.f;

	if (waypoint_type == _waypoint_off_screen || ab * ab <= bx * bx + ay * ay)
	{
		real factor = square_root(ab * ab / (bx * bx + ay * ay));

		screen_position.x *= factor;
		screen_position.y *= factor;
		waypoint_type = _waypoint_off_screen;

		edge_theta = -arctangent(screen_position.x, screen_position.y);
		if (!TEST_FLAG(arrow->flags, _hud_waypoint_dont_rotate_offscreen_bit))
		{
			theta = -arctangent(screen_position.x, screen_position.y);
		}
	}

	screen_position.x += (render.camera.viewport_bounds.x1 - render.camera.viewport_bounds.x0) / 2;
	screen_position.y += (render.camera.viewport_bounds.y1 - render.camera.viewport_bounds.y0) / 2;
	match_assert("c:\\halo\\SOURCE\\interface\\hud_nav_points.c", 615, waypoint_type!=NONE);
	if (in_view_only && waypoint_type==_waypoint_off_screen)
		return;
#ifdef HALO_HALO2
	HALO2({ extern short h2_hud_nav_point_arrow(char const *); extern int h2_hud_nav_point_draw(short, short, short, real, real, real, real); short h2_arrow = h2_hud_nav_point_arrow(arrow->name); if (h2_arrow != NONE) { h2_hud_nav_point_draw(local_player_index, h2_arrow, waypoint_type, screen_position.x, screen_position.y, waypoint_type==_waypoint_off_screen ? edge_theta : 0.0f, distance); return; } /* port: a Halo 2 level's multiplayer goal as Halo 2's waypoint arrow of its kind, no distance (h2_hud.c) */ })
#endif
	{
		long bitmap_index = hud_globals->waypoint.arrow_bitmap.index;
		struct bitmap_data const *bitmap = NULL;
		real_rectangle2d const *clip = NULL;

		/* port: with a fallback, the first of the arrow and it that has a
		sprite for the view, at its own rotation */
		if (fallback_name)
		{
			struct hud_waypoint_arrow *chosen = hud_nav_point_arrow(nav_index, waypoint_type, fallback_name,
				&bitmap, &clip);

			if (!chosen)
				return;
			if (chosen != arrow)
			{
				arrow = chosen;
				theta = waypoint_type==_waypoint_off_screen &&
					!TEST_FLAG(arrow->flags, _hud_waypoint_dont_rotate_offscreen_bit) ? edge_theta : 0.0f;
			}
		}
		else
			hud_retrieve_bitmap_and_bounding_rect(bitmap_index, arrow->sequence_indices[waypoint_type], 0, &bitmap, &clip);
		if (bitmap && _texture_cache_bitmap_get_hardware_format((struct bitmap_data *)bitmap, FALSE, TRUE))
		{
			point2d corner;
			byte alpha;
			real_rgb_color rgb_temp;

			scale *= mcc_hud_bitmap_scale(bitmap_index); /* port: preserve MCC waypoint bitmap scaling. */
			corner.x = (short)screen_position.x;
			corner.y = (short)screen_position.y;
			alpha = PIN(255 * fast_ftol_C(arrow->opacity), 0, 255);
			pixel32_to_real_rgb_color(arrow->color, &rgb_temp);
			rgb_temp.red *= PIN(1.f - arrow->fade, 0.f, 1.f);
			rgb_temp.green *= PIN(1.f - arrow->fade, 0.f, 1.f);
			rgb_temp.blue *= PIN(1.f - arrow->fade, 0.f, 1.f);
#ifdef HALO_OPENXR
			vr_render_waypoint_begin(corner.x, corner.y,
				render.camera.viewport_bounds.x1 - render.camera.viewport_bounds.x0,
				render.camera.viewport_bounds.y1 - render.camera.viewport_bounds.y0);
#endif
			hud_draw_bitmap_direct(bitmap, _hud_anchor_center, &corner, clip, scale, theta, ((pixel32)alpha << 24) | real_rgb_color_to_pixel32(&rgb_temp), FALSE);

			if (waypoint_type != _waypoint_off_screen)
			{
				struct hud_absolute_placement_definition placement;
				struct number_hud_element_definition numbers;
				real fractional_value;

				distance *= 3.048f;
				memset(&placement, 0, sizeof(struct hud_absolute_placement_definition));
				memset(&numbers, 0, sizeof(struct number_hud_element_definition));
				placement.corner = _hud_anchor_top_left;
				numbers.colors.color = ((pixel32)alpha << 24) | real_rgb_color_to_pixel32(&rgb_temp);
				numbers.colors.flash_color = ((pixel32)alpha << 24) | real_rgb_color_to_pixel32(&rgb_temp);
				numbers.digits = 3;
				numbers.fractional_digits = 1;
				numbers.number_flags = FLAG(_hud_number_show_all_leading_zeros_bit) | FLAG(_hud_number_show_trailing_m_bit);

				numbers.placement.offset.x = corner.x + (bitmap->width * (clip->x1 - clip->x0) / 2.f) * scale * 0.33f;
				numbers.placement.offset.y = corner.y + (bitmap->height * (clip->y1 - clip->y0) / 2.f) * scale * 0.66f;
				numbers.placement.offset.x -= render.camera.window_bounds.x0 - render.camera.viewport_bounds.x0;
				numbers.placement.offset.y -= render.camera.window_bounds.y0 - render.camera.viewport_bounds.y0;

				fractional_value = power(10.f, 4.f);
				hud_draw_numbers(local_player_index, &placement, &numbers,
					fast_ftol_C(distance), fast_ftol(fmod(fabs((real)(fractional_value * distance)), fractional_value)),
					FLAG(_hud_draw_halo_pc_waypoint_bit), 0, 0.f);
			}
#ifdef HALO_OPENXR
			vr_render_hud_end();
#endif
		}
	}

	{
		short corrupt_index = check_stack_buffer(stack_buffer);
		match_vassert("c:\\halo\\SOURCE\\interface\\hud_nav_points.c", 675, return_eip == get_return_eip(), "corrupt return address!");
		match_vassert("c:\\halo\\SOURCE\\interface\\hud_nav_points.c", 675, corrupt_index == NONE, csprintf(temporary, "corrupt stack at %d!", corrupt_index));
	}

	return;
}

/* Draw the nearest casualties through the ordinary waypoint path, without
 * allocating or replacing any of the map's four scripted nav-point slots.
 * A fixed draw bound also limits native line-of-sight tests per local view. */
static void hud_render_medical_nav_points(short local_player_index)
{
	struct { long unit; real_point3d position; real distance; } nearest[MAXIMUM_NUMBER_OF_NAV_POINTS];
	struct player_datum *player, *candidate;
	struct unit_datum *viewer;
	struct data_iterator iterator;
	real_point3d head;
	short count = 0, index, other, arrow = NONE;
	long player_index;
	if (!VALID_INDEX(local_player_index, MAXIMUM_NUMBER_OF_LOCAL_PLAYERS) || !hud_globals ||
		hud_globals->waypoint.arrow_bitmap.index == NONE) return;
	player_index = local_player_get_player_index(local_player_index);
	player = player_try_and_get(player_index);
	if (!player || player->local_player_index != local_player_index) return;
	viewer = (struct unit_datum *)object_try_and_get_and_verify_type(player->unit_index, _object_mask_biped);
	if (!viewer) return;
	data_iterator_new(&iterator, player_data);
	while ((candidate = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		real_point3d position;
		real radius, x, y, z, distance;
		if (candidate->quit_out_of_game || !extraction_medical_ally_incapacitated(player->unit_index, candidate->unit_index) ||
			unit_get(candidate->unit_index)->unit.player_index != iterator.datum_index) continue;
		object_get_bounding_sphere(candidate->unit_index, &position, &radius);
		render_interpolation_object_point(candidate->unit_index, &position);
		position.z += .35f;
		x = position.x - viewer->object.bounding_sphere_center.x;
		y = position.y - viewer->object.bounding_sphere_center.y;
		z = position.z - viewer->object.bounding_sphere_center.z;
		distance = x*x + y*y + z*z;
		if (!valid_real(distance)) continue;
		for (index = 0; index < count && distance >= nearest[index].distance; index++) {}
		if (index >= NUMBEROF(nearest)) continue;
		for (other = MIN(count, NUMBEROF(nearest)-1); other > index; other--) nearest[other] = nearest[other-1];
		nearest[index].unit = candidate->unit_index;
		nearest[index].position = position; nearest[index].distance = distance;
		count = MIN(count+1, NUMBEROF(nearest));
	}
	if (!count) return;
	for (index = 0; index < hud_globals->waypoint.arrows.count; index++)
	{
		struct hud_waypoint_arrow *style = TAG_BLOCK_GET_ELEMENT(&hud_globals->waypoint.arrows, index, struct hud_waypoint_arrow);
		if (!_stricmp(style->name, "default")) arrow = index;
		if (!_stricmp(style->name, "target_blue")) { arrow = index; break; }
	}
	if (arrow == NONE) return; /* A custom HUD need not supply medical art. */
	unit_get_head_position(player->unit_index, &head);
	for (index = 0; index < count; index++)
	{
		short screen = hud_get_nav_point_render_type(local_player_index, &head, &nearest[index].position, nearest[index].unit);
		custom_render_nav_point(local_player_index, &nearest[index].position, arrow, screen);
	}
}

/* Saved marker indices refer to the current scenario and HUD tags. */
static boolean hud_nav_point_valid(struct hud_nav_point_datum const *point)
{
	if (point->type==NONE || point->reference_index==NONE || !hud_globals ||
		point->nav_index<0 || point->nav_index>=hud_globals->waypoint.arrows.count)
		return FALSE;
	switch (point->type)
	{
	case _hud_nav_point_type_flag:
		return point->reference_index>=0 && point->reference_index<global_scenario_get()->cutscene_flags.count;
	case _hud_nav_point_type_object:
		/* Object indices are salted handles, validated at lookup. */
		return TRUE;
	case _hud_nav_point_type_game_engine_flag:
		return point->reference_index>=0 && point->reference_index<MAX(32, HALO_PORT_MAXIMUM_NETWORK_PLAYERS) &&
			game_engine_get_goal_in_use((short)point->reference_index);
	default:
		return FALSE;
	}
}

void hud_render_nav_points(
	short local_player_index)
{
	if (local_player_index!=NONE &&
		(local_player_get_player_index(local_player_index)==NONE ?
			NONE :
			player_get(local_player_get_player_index(local_player_index))->unit_index)!=NONE &&
		hud_globals->waypoint.arrow_bitmap.index!=NONE)
	{
		struct hud_nav_point_player_datum *datum = get_nav_point_datum(local_player_index);
		short nav_point_index;

		for (nav_point_index = 0; nav_point_index<HALO_PORT_MAXIMUM_NAV_POINTS; nav_point_index++)
		{
			struct hud_nav_point_datum *nav_point = &datum->nav_points[nav_point_index];
			real_point3d position = { 0 };

			if (!hud_nav_point_valid(nav_point))
			{
				nav_point->type = NONE;
				continue;
			}

			switch (nav_point->type)
			{
			case _hud_nav_point_type_flag:
				position = TAG_BLOCK_GET_ELEMENT(
					&global_scenario_get()->cutscene_flags,
					nav_point->reference_index,
					struct scenario_cutscene_flag)->position;
				break;

			case _hud_nav_point_type_object:
				if (!hud_nav_object_try_and_get(nav_point->reference_index))
					continue;

				{
					real radius;
					object_get_bounding_sphere(
						nav_point->reference_index,
						&position,
						&radius);
					/* port: where the frame draws the object, so the marker
					does not step once a tick (render_interpolation.c) */
					render_interpolation_object_point(nav_point->reference_index, &position);
				}
				break;

			case _hud_nav_point_type_game_engine_flag:
				{
					real_point3d goal_position;
					position = *game_engine_get_goal_position(
						&goal_position,
						(short)nav_point->reference_index);
				}
				break;

			default:
				match_assert("c:\\halo\\SOURCE\\interface\\hud_nav_points.c", 725, !"unreachable");
				break;
			}

			position.z += nav_point->z_offset;
			/* port: a point added with no body keeps the cleared screen
			kind. A spawn can land after that update and before this draw,
			and NONE is not one of the arrow's sequences. */
			if (nav_point->screen_type==NONE)
			{
				long unit_index = local_player_get_player_index(local_player_index)==NONE ?
					NONE :
					player_get(local_player_get_player_index(local_player_index))->unit_index;

				if (unit_index==NONE)
					continue;

				{
					real_point3d head_position;

					unit_get_head_position(unit_index, &head_position);
					nav_point->screen_type = hud_get_nav_point_render_type(
						local_player_index,
						&head_position,
						&position,
						nav_point->type==_hud_nav_point_type_object ?
							nav_point->reference_index : NONE);
				}
			}
			custom_render_nav_point(
				local_player_index,
				&position,
				nav_point->nav_index,
				nav_point->screen_type);
		}
	}

	game_engine_render_nav_points(local_player_index);
#ifdef HALO_HALO2
	HALO2({ extern void h3_hud_waypoints_players(short local_player_index); h3_hud_waypoints_players(local_player_index); /* port: a Halo 3 level's teammates' waypoints (h3_hud_waypoints.c) */ })
#endif
	/* port: MCC campaign markers have separate state (mcc_campaign.c) */
	mcc_campaign_render(local_player_index);
	hud_render_medical_nav_points(local_player_index);

	return;
}

static void hud_update_nav_point_local_player(
	short local_player_index)
{
	long return_eip = get_return_eip();
	long stack_buffer[STACK_BUFFER_LENGTH];
	struct hud_nav_point_player_datum *datum;
	long unit_index;
	short nav_point_index;

	csmemset(stack_buffer, 0x62, sizeof(stack_buffer));

	datum = get_nav_point_datum(local_player_index);
	unit_index = local_player_get_player_index(local_player_index)==NONE ?
		NONE :
		player_get(local_player_get_player_index(local_player_index))->unit_index;

	for (nav_point_index = 0; nav_point_index<HALO_PORT_MAXIMUM_NAV_POINTS; nav_point_index++)
	{
		struct hud_nav_point_datum *nav_point = &datum->nav_points[nav_point_index];

		if (!hud_nav_point_valid(nav_point))
		{
			nav_point->type = NONE;
			continue;
		}

		if (unit_index!=NONE)
		{
			long reference_object_index = NONE;
			real_point3d head_position;
			real_point3d position;

			unit_get_head_position(unit_index, &head_position);

			switch (nav_point->type)
			{
			case _hud_nav_point_type_flag:
				position = TAG_BLOCK_GET_ELEMENT(
					&global_scenario_get()->cutscene_flags,
					nav_point->reference_index,
					struct scenario_cutscene_flag)->position;
				break;

			case _hud_nav_point_type_object:
				{
					struct hud_nav_object_datum *object =
						hud_nav_object_try_and_get(nav_point->reference_index);

					reference_object_index = nav_point->reference_index;
					if (!object || TEST_FLAG(object->damage_flags, _object_dead_bit))
					{
						nav_point->type = NONE;
						nav_point->reference_index = NONE;
						nav_point->nav_index = NONE;
						continue;
					}

					{
						real radius;
						object_get_bounding_sphere(
							reference_object_index,
							&position,
							&radius);
					}
				}
				break;

			case _hud_nav_point_type_game_engine_flag:
				{
					real_point3d goal_position;
					position = *game_engine_get_goal_position(
						&goal_position,
						(short)nav_point->reference_index);
				}
				break;

			default:
				break;
			}

			position.z += nav_point->z_offset;
			nav_point->screen_type = hud_get_nav_point_render_type(
				local_player_index,
				&head_position,
				&position,
				reference_object_index);
		}
	}

	match_assert_stack_frame("c:\\halo\\SOURCE\\interface\\hud_nav_points.c", 496);

	return;
}

void hud_update_nav_points(
	void)
{
	short local_player_index = local_player_get_next(NONE);

	while (local_player_index!=NONE)
	{
		hud_update_nav_point_local_player(local_player_index);
		local_player_index = local_player_get_next(local_player_index);
	}

	return;
}
