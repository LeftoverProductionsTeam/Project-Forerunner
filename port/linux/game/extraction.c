/* Native timerless Extraction and finite-Survival gear, using native controls,
 * co-op authority and the shared record. No client claims or second director.
 * Native/hardware gameplay acceptance remains separate from source presence.
 * SPDX-License-Identifier: AGPL-3.0-or-later */
#include "cseries.h"
#include "devices/device_controls.h"
#include "devices/devices.h"
#include "ai/ai.h"
#include "ai/ai_scenario_definitions.h"
#include "ai/ai_script.h"
#include "ai/actors.h"
#include "game/game.h"
#include "game/game_engine.h"
#include "game/game_globals.h"
#include "game/players.h"
#include "math/real_math.h"
#include "game/player_queues_new.h"
#include "hs/hs.h"
#include "hs/object_lists.h"
#include "hs/hs_scenario_definitions.h"
#include "networking/network_game_globals.h"
#include "networking/network_server_manager.h"
#include "game/game_allegiance.h"
#include "cutscene/cinematics.h"
#include "cutscene/recorded_animations.h"
#include "game_modes.h"
#include "interface/hud.h"
#include "interface/hud_messaging.h"
#include "sound/game_sound.h"
#include "sound/sound_definitions.h"
#include "gear.h"
#include "interface/player_ui.h"
#include "objects/objects.h"
#include "objects/object_types.h"
#include "objects/damage.h"
#include "physics/collisions.h"
#include "physics/collision_bsp.h"
#include "physics/collision_bsp_definitions.h"
#include "scenario/scenario.h"
#include "scenario/scenario_definitions.h"
#include "structures/structure_bsp_definitions.h"
#include "tag_files/files.h"
#include "tag_files/tag_groups.h"
#include "tag_files/tag_files.h"
#include "units/biped_definitions.h"
#include "items/weapons.h"
#include "items/equipment_definitions.h"
#include "items/weapon_definitions.h"
#include "units/units.h"
#include "units/vehicles.h"
#include "units/vehicle_definitions.h"
#include "units/unit_definitions.h"
#include "extraction.h"
#include "network_coop.h"
#include "halo_ui_map_list.h"
#if HALO_MCC && defined(HALO_SPARK_MODE_RECEIPTS) && defined(HALO_64BIT)
#include "mcc_cache_format.h"
#include "mcc_package.h"
#endif
#include "network_chat.h"
#include "network_distributed.h"
#include "network_rules.h"
#include "coop_enemies.h"
#include "coop_scripts.h"
#include "../include/halo_port_limits.h"
#include "../src/port_config.h"
#include "../src/log_address.h"
#ifdef HALO_GAME_BROWSER
#include "../src/delta_peer.h"
#endif
#include <string.h>
#include <stdio.h>

/* Existing native notice/ownership interfaces; no new packet or wire state. */
short distributed_client_machines(long *machines, short maximum);
long distributed_player_machine(short player_index);
void distributed_send_notice_to_machine(long machine_index, char const *text);
void platform_log(char const *format, ...);

enum extraction_phase
{
	_extraction_hub, _extraction_deployed, _extraction_activating,
	_extraction_ready, _extraction_settling, _extraction_returned,
	_extraction_losing, _extraction_cancelling, _extraction_lost
};

enum
{
	EXTRACTION_EXIT_NOTICE_STABLE_TICKS = 3,
	EXTRACTION_SQUAD_MEMBERS = 6,
	EXTRACTION_SQUADS = (HALO_PORT_MAXIMUM_NETWORK_PLAYERS + EXTRACTION_SQUAD_MEMBERS - 1) / EXTRACTION_SQUAD_MEMBERS
};

/* Read-only view of one completed transaction, never a second gear authority.
 * Detailed reports live for this session; persistent outcome/stash remain in gear. */
struct extraction_report
{
	boolean staged, ready, statistics, announced, mission, presented;
	unsigned long balance_before, paid;
	byte run[GEAR_ID_BYTES];
	short outcome, weapon_count, grenades[2], kills, deaths;
	struct game_modes_inventory_weapon weapons[GAME_MODES_INVENTORY_WEAPONS];
};

enum extraction_guidance_route
{
	_extraction_guidance_route_outbound,
	_extraction_guidance_route_return,
	NUMBER_OF_EXTRACTION_GUIDANCE_ROUTES
};

#define EXTRACTION_GUIDANCE_ROUTE_FLAGS 12
#define EXTRACTION_GUIDANCE_ROUTE_REACH .55f

enum extraction_hud_bank_page
{
	_extraction_bank_closed, _extraction_bank_items, _extraction_bank_actions, _extraction_bank_confirm, _extraction_bank_report, _extraction_bank_carried, _extraction_bank_order
};

enum extraction_hud_bank_row
{
	_extraction_bank_summary, _extraction_bank_deposit, _extraction_bank_deploy, _extraction_bank_keep_stash,
	_extraction_bank_select_deposit, _extraction_bank_unarmed, _extraction_bank_one,
	_extraction_bank_reserve_one, _extraction_bank_reserve_two, _extraction_bank_first_weapon
};

struct extraction_run
{
	long player, unit, activation_ticks, retry_tick;
	boolean restore_pose;
	long restore_unit;
	short restore_bsp;
	real_point3d restore_position;
	real_vector3d restore_forward, restore_up;
	short local_player;
	enum extraction_phase phase;
	boolean blocked, loadout_seen, stash_preview, discard_stash, field_reached, field_exit_ready;
	byte owner[GEAR_ID_BYTES];
	byte discard_id[GEAR_ID_BYTES];
	unsigned long discard_generation, gear_page_generation;
	long discard_unit, discard_after, discard_deadline;
	long gear_sale_at;
	byte gear_sale_id[GEAR_ID_BYTES];
	long dropship;
	short dropship_team;
	/* A quote reserves spending room only. Nothing is debited before arrival. */
	long booked_ship;
	unsigned long booked_fare;
	short booked_faction;
	boolean ride_boarded, fare_retry;
	unsigned long fare_failed_at;
	short report_page, gear_page, start_kills, start_deaths, npc_kills;
	short overshields, camouflage;
	boolean bank_full_notice[2];
	long overshield_body;
	boolean overshield_active;
	boolean gear_browser;
	char const *supply_status;
	struct
	{
		long unit, control, confirm_after, confirm_until;
		unsigned long generation;
		short row, action, report_page, deposit_row, deposit_grenade;
		long deposit_weapon;
		enum extraction_hud_bank_page page;
	} hud_bank;
	struct
	{
		long unit, item, confirm_after, confirm_until;
		unsigned long generation;
		short row;
		enum extraction_terminal_action action;
		boolean open;
	} field_hud;
	boolean statistics_started, hub_briefed, ground_evacuation;
	boolean resupply_visited, guidance_active, field_use_held;
	byte field_call_offers;
	boolean field_exit_notice_pending, field_exit_notice_sent, objectives_announced;
	byte field_exit_stable_ticks;
	byte guidance_route_next[NUMBER_OF_EXTRACTION_GUIDANCE_ROUTES];
	short guidance_flag;
	long guidance_unit, guidance_object;
	short squad;
	unsigned long squad_operation;
	struct extraction_report report;
	struct gear_session gear;
};

struct extraction_squad_choice
{
	byte owner[GEAR_ID_BYTES];
	byte escrow_run[GEAR_ID_BYTES];
	unsigned long escrow_operation;
	short squad, faction;
	boolean remembered;
};

enum
{
	_extraction_hub_deploy_control,
	_extraction_hub_loadout_control,
	_extraction_hub_debrief_control,
	NUMBER_OF_EXTRACTION_HUB_CONTROLS
};

static char const *const extraction_hub_control_names[2][NUMBER_OF_EXTRACTION_HUB_CONTROLS] = {
	{ "extraction_unsc_deploy", "extraction_unsc_loadout", "extraction_unsc_debrief" },
	{ "extraction_covenant_deploy", "extraction_covenant_loadout", "extraction_covenant_debrief" }
};

static wchar_t const *const extraction_hub_prompts[NUMBER_OF_EXTRACTION_HUB_CONTROLS] = {
	L"Press %action to deploy",
	L"Press %action to open the gear terminal",
	L"Press %action for operation report"
};

static char const *const extraction_store_names[2] = {
	"extraction_unsc_store", "extraction_covenant_store"
};
static wchar_t const extraction_store_prompt[] = L"Press %action to open the supply store";
static wchar_t const extraction_air_call_prompt[] = L"Press %action to call your evacuation aircraft";
static wchar_t const extraction_ground_call_prompt[] = L"Press %action to request ground evacuation";
static wchar_t const *const extraction_faction_briefing_prompts[2] = {
	L"Press %action for the UNSC briefing", L"Press %action for the Covenant briefing"
};
static wchar_t const extraction_squad_prompt[] = L"Squad Selector | Press %action to choose a squad";

static char const *const extraction_ground_call_names[2] = {
	"extraction_unsc_ground_call", "extraction_cov_ground_call"
};
static char const *const extraction_ground_zone_names[2] = {
	"extraction_unsc_ground_zone", "extraction_cov_ground_zone"
};

enum
{
	_extraction_guidance_deploy,
	_extraction_guidance_resupply,
	_extraction_guidance_call,
	_extraction_guidance_bank,
	NUMBER_OF_EXTRACTION_GUIDANCE_FLAGS
};

static struct
{
	boolean bound, admitted, suspended, suspension_announced, separate_hubs;
	boolean native_mode_checked, authored_extraction, lan_session_gear;
	boolean regional_receipt_checked, regional_receipt_valid;
	struct extraction_pool_map pools;
	boolean survival, evacuation, completion_notified, squad_script_warning, squad_notice_warning, squad_radio_warning;
	short deploy_name, activate_name, loadout_name, debrief_name, zone, return_zone;
	short ground_calls[2], ground_zones[2];
	boolean field_use_ground[2], field_use_air[2];
	short guidance_flags[2][NUMBER_OF_EXTRACTION_GUIDANCE_FLAGS], guidance_arrow;
	short guidance_routes[2][NUMBER_OF_EXTRACTION_GUIDANCE_ROUTES][EXTRACTION_GUIDANCE_ROUTE_FLAGS];
	byte guidance_route_counts[2][NUMBER_OF_EXTRACTION_GUIDANCE_ROUTES];
	short dropship_return_zones[2];
	short dropship_names[2]; /* native named UNSC/Covenant vehicles; optional */
	short dropship_activate_names[2], dropship_zones[2]; /* optional paired field routes */
	short dropship_boarding_groups[2]; /* optional host-derived native outputs */
	short dropship_landing_groups[2]; /* optional touchdown or transfer output */
	boolean dropship_hover_transfer[2], dropship_hover_home[2];
	short dropship_call_groups[2]; /* optional faction-specific evacuation requests */
	/* Full native handles for this arrival, cleared by actual LZ boarding. */
	long dropship_evacuating[2], dropship_banked[2], dropship_completed[2];
	boolean dropship_return_stop[2];
	short faction_names[2], faction_profiles[2]; /* optional native hub choices */
	short faction_hubs[2]; /* paired authored start volumes */
	short faction_hub_bsps[2]; /* compiled start ownership on regional maps */
	short faction_arrival_staging[2];
	short hub_controls[2][NUMBER_OF_EXTRACTION_HUB_CONTROLS];
	long faction_bipeds[2];
	short faction_variants[2]; /* optional nonautomatic native biped placements */
	long last_tick;
	/* Optional hub choices only; native scripts still own mission objectives,
	 * and every member keeps their existing independent gear transaction. */
	struct {
		short name, ready_group, pool_region, bot_encounter;
		char title[25], briefing[81], task[81];
		unsigned long operation;
		boolean notified, banked, unconfirmed_escape, bots_deployed;
	} squads[EXTRACTION_SQUADS];
	/* A full replacement roster can join while every squad still has
	 * one operation's worth of disconnected survivors awaiting storage.
	 * Only live runs occupy seats. No changes to player or squad limits. */
	struct extraction_squad_choice squad_choices[HALO_PORT_MAXIMUM_NETWORK_PLAYERS +
		EXTRACTION_SQUADS * EXTRACTION_SQUAD_MEMBERS];
	short next_squad_choice;
} extraction;
/* The solo menu chooses a mode for the launch. A direct editor launch can
 * still request Extraction explicitly through its scoped configuration. */
static enum
{
	_extraction_solo_external,
	_extraction_solo_campaign,
	_extraction_solo_operation
} extraction_solo_launch;

static struct extraction_run extraction_runs[HALO_PORT_MAXIMUM_NETWORK_PLAYERS];

struct extraction_supply_flight
{
	char const *dispatch, *cancel, *busy, *delivered, *aborted, *cargo;
	short bsp;
};

static struct extraction_supply_flight const extraction_supply_flights[] = {
	{ "supply_unsc_dispatch", "supply_unsc_cancel", "supply_unsc_busy",
		"supply_unsc_delivered", "supply_unsc_aborted", "supply_unsc_cargo", 0 },
	{ "supply_cov_dispatch", "supply_cov_cancel", "supply_cov_busy",
		"supply_cov_delivered", "supply_cov_aborted", "supply_cov_cargo", 11 }
};

struct extraction_supply_order
{
	boolean enabled, active, cancelling;
	short cargo, delivered, aborted, product;
	struct extraction_supply_product products[EXTRACTION_STORE_LIMIT];
	long buyer;
	byte owner[GEAR_ID_BYTES];
};

static struct extraction_supply_order extraction_supply_orders[NUMBEROF(extraction_supply_flights)];

struct extraction_supply_product const extraction_supply_catalog[EXTRACTION_SUPPLY_PRODUCTS] = {
	{ "Overshield", "powerups\\over shield", 25, EQUIPMENT_DEFINITION_TAG },
	{ "Rocket launcher", "weapons\\rocket launcher\\rocket launcher", 50, WEAPON_DEFINITION_TAG },
	{ "Warthog", "vehicles\\warthog\\mp_warthog", 100, VEHICLE_DEFINITION_TAG }
};

static void extraction_bind_supply(void);

/* Medical state is transient host authority, not a second save or inventory.
 * A native death is never cleared. New bodies/full player handles get new state. */
static struct
{
	long player, unit, deadline, last_damage, healer, healer_unit, progress, last_control, received_tick;
	unsigned int epoch;
	boolean downed, used;
} medical_players[HALO_PORT_MAXIMUM_NETWORK_PLAYERS];
static boolean medical_enabled, medical_received, medical_restored, medical_resume;
static long medical_tick = NONE, medical_seconds = 5, medical_bleed_seconds = 30;
static void extraction_bind(void);
static void extraction_medical_reset(void);
static void extraction_medical_update(void);
static boolean extraction_players_returned(void);
static struct extraction_squad_choice *extraction_squad_choice(byte const owner[GEAR_ID_BYTES]);
static char const *extraction_resolve_owner(struct player_datum const *player, long player_index, byte owner[GEAR_ID_BYTES]);

/* Match Halo's three native forced-death requests. Do not consume the flags,
 * clear death, or substitute settlement for native death and loot disposal. */
static boolean extraction_unit_pending_death(struct unit_datum const *unit)
{
	return (unit->object.damage_flags & (FLAG(_object_die_act_of_god_bit) |
		FLAG(_object_die_act_of_god_silent_bit) | FLAG(_object_die_act_of_god_no_statistics_bit))) != 0;
}

#if HALO_MCC && defined(HALO_SPARK_MODE_RECEIPTS) && defined(HALO_64BIT)
static boolean extraction_has_regional_receipt(void)
{
	if (!extraction.regional_receipt_checked)
	{
		char path[128];
		extraction.regional_receipt_checked = TRUE;
		extraction.regional_receipt_valid = mcc_package_map_path(tag_get_name(global_scenario_index), path) &&
			ui_map_list_spark_read_pools(path, &extraction.pools) == _ui_map_mode_regional_extraction;
	}
	return extraction.regional_receipt_valid;
}
#endif

static boolean extraction_authoritative_scene(void)
{
	if (!global_scenario)
		return FALSE;
	if (global_scenario->type == _scenario_type_solo)
		return game_connection() == _game_connection_local ||
			(game_connection() == _game_connection_network_server && network_coop_active());
#if HALO_MCC && defined(HALO_SPARK_MODE_RECEIPTS) && defined(HALO_64BIT)
	if (game_connection() == _game_connection_network_server &&
#ifdef HALO_REGIONAL_EXTRACTION_PREVIEW
		ui_map_list_hosting_regional_extraction() &&
#else
		!config_boolean("network.online") &&
#endif
		config_boolean("game.extraction") && network_regional_independent_bsp_ready())
		return extraction_has_regional_receipt();
#endif
	return FALSE;
}

static boolean extraction_host_firefight_requested(void)
{
	return game_connection() == _game_connection_network_server && config_boolean("network.firefight_encounter");
}

void extraction_select_solo(boolean operation)
{
	extraction_solo_launch = operation ? _extraction_solo_operation : _extraction_solo_campaign;
}

static boolean extraction_authored_hub(void)
{
	if (!extraction.native_mode_checked)
	{
		extraction.native_mode_checked = TRUE;
		extraction.authored_extraction =
			(scenario_object_name_index_from_string(global_scenario, "extraction_deploy") != NONE ||
			 (scenario_object_name_index_from_string(global_scenario, "extraction_unsc_deploy") != NONE &&
			  scenario_object_name_index_from_string(global_scenario, "extraction_covenant_deploy") != NONE)) &&
			(scenario_object_name_index_from_string(global_scenario, "extraction_activate") != NONE ||
			 (scenario_object_name_index_from_string(global_scenario, "extraction_pelican_activate") != NONE &&
			  scenario_object_name_index_from_string(global_scenario, "extraction_spirit_activate") != NONE));
	}
	return extraction.authored_extraction;
}

/* A guest can observe the hub but only the host owns gear. Even a single
 * missing grenade can be a deposit. Never infer a throw from that count. */
boolean extraction_map_can_bank(void)
{
	return global_scenario && (global_scenario->type == _scenario_type_solo ?
		extraction_authored_hub() : extraction_regional_hud_active());
}

boolean extraction_mode_selected(void)
{
	if (!global_scenario)
		return FALSE;
	if (global_scenario->type == _scenario_type_solo)
	{
		/* Classic solo menu paths always clear the operation choice. A
		 * private co-op host picks the encounter mode in its lobby. */
		if (game_connection() == _game_connection_local)
		{
			if (extraction_solo_launch == _extraction_solo_campaign)
				return FALSE;
			if (extraction_solo_launch == _extraction_solo_operation)
				return TRUE;
		}
		if (!config_boolean("game.extraction"))
			return FALSE;
		/* A saved setting alone cannot turn a normal campaign into an
		 * operation. Direct launches and co-op need an authored hub. */
		return extraction_authored_hub();
	}
	return global_scenario->type == _scenario_type_multiplayer && extraction_authoritative_scene();
}

static boolean extraction_requested(void)
{
	return extraction_authoritative_scene() &&
		(extraction_mode_selected() || coop_enemies_firefight_gear_active());
}

static short extraction_faction(short team)
{
	/* Native multiplayer player and object teams use the red/blue indices.
	 * Campaign and co-op keep their independent AI allegiance values. */
	if (global_scenario && global_scenario->type == _scenario_type_multiplayer)
		return team == _team_red ? 0 : team == _team_blue ? 1 : NONE;
	if (team == _game_team_player || team == _game_team_human) return 0;
	return team == _game_team_covenant ? 1 : NONE;
}

boolean extraction_owns_map(void)
{
	return extraction_mode_selected() && !extraction.survival && extraction_requested() && extraction.bound && extraction.admitted;
}

/* Quarantine ends only on a new world. Never resume banking in place. */
boolean extraction_restart_required(void)
{
	return extraction.suspended && extraction_owns_map();
}

boolean extraction_regional_hud_active(void)
{
#if HALO_MCC && defined(HALO_SPARK_MODE_RECEIPTS) && defined(HALO_64BIT)
	struct game_variant const *variant;

	if (!global_scenario || global_scenario->type != _scenario_type_multiplayer)
		return FALSE;
	if (game_connection() != _game_connection_network_client)
		return extraction_owns_map() && extraction.regional_receipt_valid;
	if (!network_regional_independent_bsp_ready()) return FALSE;

	/* Presentation only. A guest reads the host's existing locked variant and
	 * its own validated map receipt. Interaction and gear still belong to the host. */
	variant = game_engine_get_variant();
	return variant && !wcsncmp(variant->human_readable_game_description, L"Extraction",
		NUMBEROF(variant->human_readable_game_description)) && extraction_has_regional_receipt();
#else
	return FALSE;
#endif
}

struct extraction_pool_map const *extraction_regional_pool_map(void)
{
	if (extraction_authoritative_scene() && extraction.pools.region_count > 0)
		return &extraction.pools;
	return NULL;
}

static unsigned short extraction_start_hubs(struct player_starting_location const *start)
{
	unsigned short hubs = 0;
	short faction;

	for (faction = 0; faction < NUMBEROF(extraction.faction_hubs); faction++)
		if (extraction.faction_hubs[faction] != NONE &&
			scenario_trigger_volume_test_point(extraction.faction_hubs[faction], &start->position))
			hubs |= FLAG(faction);
	return hubs;
}

static void extraction_prepare_spawn_binding(void)
{
	/* The first native spawn can run before the regular Extraction tick. */
	if (!extraction.bound && extraction_authoritative_scene())
	{
		if (extraction_mode_selected())
			extraction_bind();
	}
}

short extraction_player_spawn_bsp(long player_index)
{
	struct player_datum const *player = player_try_and_get(player_index);
	short faction = player ? extraction_faction((short)player->team_index) : NONE;

	extraction_prepare_spawn_binding();
	return faction != NONE && extraction_owns_map() ? extraction.faction_hub_bsps[faction] : NONE;
}

boolean extraction_player_start_allowed(long player_index, struct player_starting_location const *start)
{
	struct player_datum const *player;
	short faction;

	extraction_prepare_spawn_binding();
	if (!extraction_owns_map() || extraction.faction_hubs[0] == NONE)
		return TRUE;
	player = player_try_and_get(player_index);
	faction = player ? extraction_faction((short)player->team_index) : NONE;
	return faction != NONE && extraction_start_hubs(start) == FLAG(faction) &&
		(extraction.faction_hub_bsps[faction] == NONE ||
		 start->structure_bsp_reference_index == extraction.faction_hub_bsps[faction]);
}

typedef char extraction_voice_groups_fit_byte[
	(2 + EXTRACTION_SQUADS + HALO_PORT_MAXIMUM_NETWORK_MACHINES <= 256) ? 1 : -1];

short extraction_voice_group(long player_index, long machine_index)
{
	struct player_datum *player;
	struct extraction_run const *run;
	short isolated, faction;
	long slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index);
	if (!game_in_progress() || game_connection() != _game_connection_network_server || !extraction_requested() ||
		!VALID_INDEX(machine_index, HALO_PORT_MAXIMUM_NETWORK_MACHINES)) return NONE;
	isolated = (short)(2 + EXTRACTION_SQUADS + machine_index);
	/* Do not broadcast between operations while native admission is pending.
	 * A rejected ordinary map then keeps the inherited co-op radio behavior. */
	if (!extraction.bound) return isolated;
	if (!extraction.admitted) return NONE;
	if (extraction.suspended) return isolated;
	player = player_try_and_get(player_index);
	if (!player || player->quit_out_of_game) return isolated;
	run = VALID_INDEX(slot, NUMBEROF(extraction_runs)) ? &extraction_runs[slot] : NULL;
	if (run && run->player == player_index && VALID_INDEX(run->squad, NUMBEROF(extraction.squads)) &&
		extraction.squads[run->squad].name != NONE) return (short)(2 + run->squad);
	faction = extraction_faction((short)player->team_index);
	return faction != NONE ? faction : isolated;
}

boolean extraction_script_players(char const *name, long *object_list)
{
	short squad, index;
	if (!name || !object_list) return FALSE;
	for (squad = 0; squad < NUMBEROF(extraction.squads); squad++)
	{
		char query[32];
		snprintf(query, sizeof(query), "forerunner_squad_%02d_players", squad + 1);
		if (!strcmp(name, query)) break;
	}
	if (squad == NUMBEROF(extraction.squads)) return FALSE;
	*object_list = NONE;
	if (!extraction_owns_map() || extraction.suspended || extraction.squads[squad].name == NONE ||
		!extraction.squads[squad].operation) return TRUE;
	/* Legacy campaign conveniences can broaden a single player's action to
	 * followers. Authored operations already have an exact native policy. */
	if (!coop_scripts_native_player_actions())
	{
		if (!extraction.squad_script_warning)
		{
			extraction.squad_script_warning = TRUE;
			platform_log("extraction: squad script queries require network.coop_script_adaptations=false at map start");
		}
		return TRUE;
	}
	*object_list = object_list_new();
	if (*object_list == NONE) return TRUE;
	for (index = 0; index < NUMBEROF(extraction_runs); index++)
	{
		struct extraction_run const *run = &extraction_runs[index];
		struct player_datum *player;
		struct unit_datum *unit;
		byte owner[GEAR_ID_BYTES];
		if (run->squad != squad || run->squad_operation != extraction.squads[squad].operation ||
			(run->phase != _extraction_deployed && run->phase != _extraction_activating && run->phase != _extraction_ready &&
			 run->phase != _extraction_settling && run->phase != _extraction_returned)) continue;
		player = player_try_and_get(run->player);
		if (!player || player->quit_out_of_game || player->unit_index != run->unit || !run->gear.opened ||
			extraction_resolve_owner(player, run->player, owner) || memcmp(owner, run->owner, GEAR_ID_BYTES)) continue;
		unit = (struct unit_datum *)object_try_and_get_and_verify_type(run->unit, _object_mask_biped);
		if (!unit || unit->unit.player_index != run->player || TEST_FLAG(unit->object.damage_flags, _object_dead_bit) ||
			extraction_unit_pending_death(unit)) continue;
		if (!object_list_add(*object_list, run->unit))
		{
			/* An incomplete list must never make an ALL objective pass early. */
			object_list_delete(*object_list); *object_list = NONE; return TRUE;
		}
	}
	object_list_mark_players(*object_list);
	return TRUE;
}

boolean extraction_script_notice(char const *name, short message_index)
{
	short squad;
	long list, reference, object;
	char query[32], text[128];
	boolean objective = FALSE;
	if (!name) return FALSE;
	for (squad = 0; squad < NUMBEROF(extraction.squads); squad++)
	{
		snprintf(query, sizeof(query), "forerunner_squad_%02d_notice", squad + 1);
		if (!strcmp(name, query)) break;
		snprintf(query, sizeof(query), "forerunner_squad_%02d_objective", squad + 1);
		if (!strcmp(name, query)) { objective = TRUE; break; }
	}
	if (squad == NUMBEROF(extraction.squads)) return FALSE;
	snprintf(query, sizeof(query), "forerunner_squad_%02d_players", squad + 1);
	/* Reuse admission, authority, current-operation, identity and living-body
	 * checks rather than allowing a script to choose arbitrary recipients. */
	extraction_script_players(query, &list);
	if (list == NONE) return TRUE;
	if (hud_messaging_notice_text(message_index, text, objective ? sizeof(extraction.squads[squad].task) : sizeof(text)))
	{
		for (object = object_list_get_first(list, &reference); object != NONE; object = object_list_get_next(list, &reference))
		{
			struct unit_datum *unit = (struct unit_datum *)object_try_and_get_and_verify_type(object, _object_mask_biped);
			if (!unit) continue;
			if (objective) strcpy(extraction.squads[squad].task, text);
			extraction_player_notice(unit->unit.player_index, text);
		}
	}
	else if (!extraction.squad_notice_warning)
	{
		extraction.squad_notice_warning = TRUE;
		platform_log("extraction: squad notices require a nonempty plain-text HMT message, printable ASCII, at most 127 characters (80 for objectives)");
	}
	object_list_delete(list);
	return TRUE;
}

boolean extraction_script_radio(char const *name, long sound)
{
	short squad, members = 0, machine_count = 0, index, other;
	long list, reference, object;
	long players[EXTRACTION_SQUAD_MEMBERS], machines[EXTRACTION_SQUAD_MEMBERS];
	boolean play_here = FALSE, delivered = FALSE;
	char query[32];
	if (!name) return FALSE;
	for (squad = 0; squad < NUMBEROF(extraction.squads); squad++)
	{
		snprintf(query, sizeof(query), "forerunner_squad_%02d_radio", squad + 1);
		if (!strcmp(name, query)) break;
	}
	if (squad == NUMBEROF(extraction.squads)) return FALSE;
	snprintf(query, sizeof(query), "forerunner_squad_%02d_players", squad + 1);
	extraction_script_players(query, &list);
	if (list == NONE) return TRUE;
	/* One shared audio output cannot privately address only one split-screen
	 * view. A machine with any other active player must not hear this radio. */
	for (object = object_list_get_first(list, &reference); object != NONE; object = object_list_get_next(list, &reference))
	{
		struct unit_datum *unit = (struct unit_datum *)object_try_and_get_and_verify_type(object, _object_mask_biped);
		struct player_datum *player = unit ? player_try_and_get(unit->unit.player_index) : NULL;
		long machine;
		if (!player || members == NUMBEROF(players)) continue;
		players[members++] = unit->unit.player_index;
		machine = VALID_INDEX(player->local_player_index, MAXIMUM_NUMBER_OF_LOCAL_PLAYERS) ? NONE :
			distributed_player_machine((short)DATUM_INDEX_TO_ABSOLUTE_INDEX(unit->unit.player_index));
		if (machine == NONE && !VALID_INDEX(player->local_player_index, MAXIMUM_NUMBER_OF_LOCAL_PLAYERS)) continue;
		for (index = 0; index < machine_count && machines[index] != machine; index++) ;
		if (index == machine_count) machines[machine_count++] = machine;
	}
	object_list_delete(list);
	if (!members || !distributed_tag_of_group(sound, SOUND_DEFINITION_TAG)) return TRUE;
	for (index = 0; index < machine_count; index++)
	{
		struct data_iterator iterator;
		struct player_datum *player;
		boolean permitted = TRUE;
		data_iterator_new(&iterator, player_data);
		while ((player = data_iterator_next(&iterator)) != NULL)
		{
			boolean local = VALID_INDEX(player->local_player_index, MAXIMUM_NUMBER_OF_LOCAL_PLAYERS);
			if (player->quit_out_of_game || (machines[index] == NONE ? !local :
				(local || distributed_player_machine((short)DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index)) != machines[index]))) continue;
			for (other = 0; other < members && players[other] != iterator.datum_index; other++) ;
			if (other == members) { permitted = FALSE; break; }
		}
		if (!permitted)
		{
			if (!extraction.squad_radio_warning)
			{
				extraction.squad_radio_warning = TRUE;
				platform_log("extraction: private squad radio withheld from a machine with other local participants");
			}
			continue;
		}
		if (machines[index] == NONE) play_here = delivered = TRUE;
		else delivered |= network_coop_private_sound(machines[index], sound);
	}
	/* Preserve native script timing, but never play or broadcast on the host
	 * when only a remote operation is listening. Client playback stays native. */
	if (delivered) scripted_sound_new_private(sound, play_here);
	return TRUE;
}

boolean extraction_player_spawn_profile(long player_index, long *biped, short *profile, short *variant)
{
	struct player_datum *player = player_try_and_get(player_index);
	short faction;
	if (!player || !biped || !profile || !variant || !extraction.bound || !extraction.admitted ||
		extraction.suspended || !extraction_requested()) return FALSE;
	faction = extraction_faction((short)player->team_index);
	if (faction == NONE || extraction.faction_profiles[faction] == NONE ||
		(extraction.faction_bipeds[faction] == NONE && extraction.faction_hub_bsps[faction] == NONE))
		return FALSE;
	if (extraction.faction_bipeds[faction] != NONE)
		*biped = extraction.faction_bipeds[faction];
	*profile = extraction.faction_profiles[faction];
	*variant = extraction.faction_variants[faction];
	return TRUE;
}

static void extraction_notice_to_machine(long machine, short controller, char const *text)
{
	char notice[144];
	/* The existing chat/notice layer works after native weapons/HUD are banked.
	 * Its 160-byte notice packet holds the complete existing 127-byte text and
	 * controller prefix. Chat owns wrapping and drawing for every recipient. */
	if (controller == NONE) snprintf(notice, sizeof(notice), "%.127s", text);
	else snprintf(notice, sizeof(notice), "P%d | %.127s", controller + 1, text);
	if (machine == NONE && !network_chat_notice_visible())
	{
		if (controller != NONE) hud_print_notice(controller, notice);
		else
		{
			short local;
			for (local = local_player_get_next(NONE); local != NONE; local = local_player_get_next(local))
				hud_print_notice(local, notice);
		}
		return;
	}
	distributed_send_notice_to_machine(machine, notice);
}

void extraction_notice(char const *text)
{
	long machines[HALO_PORT_MAXIMUM_NETWORK_MACHINES];
	short index, count;
	/* Chat is shared by this machine's views; global notices are shown once. */
	if (local_player_get_next(NONE) != NONE) extraction_notice_to_machine(NONE, NONE, text);
	if (game_connection() == _game_connection_network_server)
	{
		count = distributed_client_machines(machines, NUMBEROF(machines));
		for (index = 0; index < count; index++) extraction_notice_to_machine(machines[index], NONE, text);
	}
}

void extraction_player_notice(long player_index, char const *text)
{
	struct player_datum *player = player_try_and_get(player_index);
	long machine;
	if (!player || player->quit_out_of_game) return;
	if (player->local_player_index >= 0 && player->local_player_index < MAXIMUM_NUMBER_OF_LOCAL_PLAYERS)
		extraction_notice_to_machine(NONE, player->local_player_index, text);
	else
	{
		machine = distributed_player_machine((short)DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index));
		if (machine != NONE)
			extraction_notice_to_machine(machine, player->network_player_data.controller_index, text);
	}
}

static void extraction_tell(struct extraction_run const *run, char const *text)
{
	extraction_player_notice(run->player, text);
	/* Keep native control/countdown decisions observable without treating an
	 * input press as host acknowledgement. No account or gear identity is logged. */
	if (config_string("debug.network_test")[0])
		platform_log("network test: extraction notice player %ld phase %d: %s",
			DATUM_INDEX_TO_ABSOLUTE_INDEX(run->player), run->phase, text);
}

void extraction_trace_player_damage(long victim, long source, long source_player, long definition, real amount, boolean killing)
{
	struct unit_datum const *target, *attacker;
	struct object_datum const *source_object;
	struct actor_datum const *actor;
	long player, slot, encounter = NONE;
	char const *name = "-";
	struct extraction_run const *run;

	if (amount <= 0.f || game_connection() != _game_connection_network_server ||
		!config_string("debug.network_test")[0] || !extraction_owns_map()) return;
	target = object_try_and_get_and_verify_type(victim, _object_mask_biped);
	if (!target || target->unit.player_index == NONE) return;
	player = target->unit.player_index;
	slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(player);
	if (!VALID_INDEX(slot, NUMBEROF(extraction_runs))) return;
	run = &extraction_runs[slot];
	/* Keep the full spawn trace. During operations only log lethal
	 * events, so the host can distinguish combat from aircraft impacts. */
	if (run->player == player && run->phase != _extraction_hub && !killing) return;

	attacker = unit_try_and_get(source);
	source_object = object_try_and_get(source);
	actor = attacker && attacker->unit.actor_index != NONE ? actor_try_and_get(attacker->unit.actor_index) : NULL;
	if (actor && actor->meta.encounter_index != NONE)
	{
		encounter = DATUM_INDEX_TO_ABSOLUTE_INDEX(actor->meta.encounter_index);
		if (VALID_INDEX(encounter, global_scenario->ai_encounters.count))
			name = TAG_BLOCK_GET_ELEMENT(&global_scenario->ai_encounters, encounter, struct encounter_definition)->name;
	}
	platform_log("extraction %s damage: tick=%ld victim=%08lx bsp=%d xyz=%.3f,%.3f,%.3f "
		"source=%08lx source_player=%08lx source_bsp=%d actor=%08lx encounter=%ld:%s source_tag=%s "
		"effect=%s amount=%.4f killing=%d phase=%d",
		run->player == player && run->phase != _extraction_hub ? "operation" : "predeploy",
		game_time_get(), (unsigned long)victim, object_get_regional_bsp(victim),
		target->object.position.x, target->object.position.y, target->object.position.z,
		(unsigned long)source, (unsigned long)source_player, source_object ? object_get_regional_bsp(source) : NONE,
		(unsigned long)(attacker ? attacker->unit.actor_index : NONE), encounter, name,
		source_object ? tag_get_name(source_object->definition_index) : "-",
		definition == NONE ? "-" : tag_get_name(definition), amount, killing, run->player == player ? (int)run->phase : NONE);
}

static void extraction_block(struct extraction_run *run, char const *text)
{
	if (!run->blocked)
	{
		extraction_tell(run, text);
		platform_log("extraction: player %ld blocked: %s", DATUM_INDEX_TO_ABSOLUTE_INDEX(run->player), text);
	}
	run->blocked = TRUE;
}

static void extraction_remember_bank(struct extraction_run const *run)
{
	short faction;
	if (run->gear.record.phase != _gear_idle || run->gear.record.outcome != _gear_escaped ||
		memcmp(run->gear.record.settled_run, run->gear.run, GEAR_ID_BYTES)) return;
	/* The durable escape outlives its player slot while the current squad
	 * still has teammates in the field or settling their runs. */
	if (run->squad_operation && VALID_INDEX(run->squad, NUMBEROF(extraction.squads)) &&
		run->squad_operation == extraction.squads[run->squad].operation)
		extraction.squads[run->squad].banked = TRUE;
	if (run->dropship == NONE) return;
	faction = extraction_faction(run->dropship_team);
	if (faction != NONE && extraction.dropship_names[faction] != NONE &&
		object_index_from_name_index(extraction.dropship_names[faction]) == run->dropship)
		extraction.dropship_banked[faction] = run->dropship;
}

static void extraction_reconcile_squad_escrow(struct gear_record const *record)
{
	struct extraction_squad_choice *choice = extraction_squad_choice(record->owner);
	short squad;

	if (!choice || !choice->escrow_operation) return;
	squad = choice->squad;
	/* Only the verified owner's exact receipt can complete this map's
	 * still-current operation. A squad with a durable escape already
	 * reports success once, regardless of other passengers' writes. */
	if (record->phase == _gear_idle && record->outcome == _gear_escaped &&
		!memcmp(record->settled_run, choice->escrow_run, GEAR_ID_BYTES) &&
		VALID_INDEX(squad, NUMBEROF(extraction.squads)) &&
		choice->escrow_operation == extraction.squads[squad].operation && !extraction.squads[squad].banked)
	{
		extraction.squads[squad].banked = TRUE;
		extraction.squads[squad].notified = FALSE;
	}
	choice->escrow_operation = 0;
}

static void extraction_clear_guidance(struct extraction_run *run)
{
	if (run->guidance_active)
	{
		if (run->guidance_object != NONE)
			hud_unit_deactivate_nav_point_with_object(run->guidance_unit, run->guidance_object);
		else
			hud_unit_deactivate_nav_point_with_flag(run->guidance_unit, run->guidance_flag);
		run->guidance_active = FALSE;
	}
}

static void extraction_run_close(struct extraction_run *run)
{
	extraction_clear_guidance(run);
	if (run->gear.opened)
	{
		/* A failed native grant removed all newly created equipment. Preserve
		 * its refund on disconnect, slot reuse and map exit as on a live retry.
		 * Actual deployments still lose gear; committed escapes finish escrow. */
		if (run->phase == _extraction_cancelling)
		{
			if (!gear_cancel_reservation(&run->gear))
				platform_log("extraction: ungranted loadout refund failed before session close");
		}
		else if (gear_lose(&run->gear))
		{
			if (run->phase == _extraction_settling) extraction_remember_bank(run);
		}
		else if (run->phase == _extraction_settling && VALID_INDEX(run->squad, NUMBEROF(extraction.squads)) &&
			run->squad_operation && run->squad_operation == extraction.squads[run->squad].operation)
		{
			struct extraction_squad_choice *choice = extraction_squad_choice(run->gear.record.owner);

			/* A disconnected escape escrow may still bank when reopened. */
			extraction.squads[run->squad].unconfirmed_escape = TRUE;
			if (choice && choice->squad == run->squad)
			{
				memcpy(choice->escrow_run, run->gear.run, GEAR_ID_BYTES);
				choice->escrow_operation = run->squad_operation;
			}
		}
		gear_close(&run->gear);
	}
	memset(run, 0, sizeof(*run));
	run->player = run->unit = run->overshield_body = NONE;
	run->dropship = NONE;
	run->local_player = NONE;
	run->squad = NONE;
	run->gear.descriptor = -1;
}

void extraction_reset(void)
{
	short index;
	for (index = 0; index < NUMBEROF(extraction_runs); index++) extraction_run_close(&extraction_runs[index]);
	memset(&extraction, 0, sizeof(extraction));
	memset(extraction_supply_orders, 0, sizeof(extraction_supply_orders));
	for (index = 0; index < NUMBEROF(extraction.squads); index++)
		extraction.squads[index].name = extraction.squads[index].ready_group = extraction.squads[index].bot_encounter = NONE;
	extraction.deploy_name = extraction.activate_name = extraction.loadout_name = extraction.debrief_name = extraction.zone = extraction.return_zone = NONE;
	extraction.dropship_names[0] = extraction.dropship_names[1] = NONE;
	extraction.dropship_activate_names[0] = extraction.dropship_activate_names[1] = NONE;
	extraction.dropship_zones[0] = extraction.dropship_zones[1] = NONE;
	extraction.dropship_return_zones[0] = extraction.dropship_return_zones[1] = NONE;
	extraction.dropship_boarding_groups[0] = extraction.dropship_boarding_groups[1] = NONE;
	extraction.dropship_call_groups[0] = extraction.dropship_call_groups[1] = NONE;
	extraction.dropship_landing_groups[0] = extraction.dropship_landing_groups[1] = NONE;
	extraction.dropship_evacuating[0] = extraction.dropship_evacuating[1] = NONE;
	extraction.dropship_banked[0] = extraction.dropship_banked[1] = NONE;
	extraction.dropship_completed[0] = extraction.dropship_completed[1] = NONE;
	extraction.faction_names[0] = extraction.faction_names[1] = NONE;
	extraction.faction_profiles[0] = extraction.faction_profiles[1] = NONE;
	extraction.faction_hubs[0] = extraction.faction_hubs[1] = NONE;
	extraction.faction_arrival_staging[0] = extraction.faction_arrival_staging[1] = NONE;
	memset(extraction.hub_controls, NONE, sizeof(extraction.hub_controls));
	extraction.faction_bipeds[0] = extraction.faction_bipeds[1] = NONE;
	extraction.last_tick = NONE;
	gear_world_reset();
	extraction_medical_reset();
}

void extraction_restored(void)
{
	extraction_reset();
	/* Saved world images can resurrect already recovered pickups. They may
	 * never produce another bank transaction; a fresh map starts a new world. */
	extraction.suspended = TRUE;
	medical_restored = medical_enabled;
}

/* Return the deployment prompt on failure, or fill owner and return NULL. */
static boolean extraction_lan_guest(long machine)
{
	unsigned long address;
	byte octets[4];
	if (!extraction.lan_session_gear || machine == NONE)
		return FALSE;
	address = network_game_server_machine_address(machine);
	octets[0] = (byte)(address >> 24); octets[1] = (byte)(address >> 16);
	octets[2] = (byte)(address >> 8); octets[3] = (byte)address;
	/* Zero and Internet Play's virtual range can be treated as local in
	 * diagnostics. Neither establishes a direct private LAN peer. */
	return octets[0] != 0 && !(octets[0] == 100 && (octets[1] & 0xc0) == 64) &&
		log_address_local(octets, sizeof(octets));
}

static char const *extraction_resolve_owner_mode(struct player_datum const *player, long player_index,
	byte owner[GEAR_ID_BYTES], boolean *session_only)
{
	boolean local = player->local_player_index >= 0 && player->local_player_index < MAXIMUM_NUMBER_OF_LOCAL_PLAYERS;
	boolean private_regional = extraction.regional_receipt_valid && extraction.lan_session_gear;
	boolean account_room = FALSE;
	short slot = (short)DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index);
	long remote_machine = !local && game_connection() == _game_connection_network_server ?
		distributed_player_machine(slot) : NONE;
#ifdef HALO_GAME_BROWSER
	account_room = delta_peer_game_on_delta() && !private_regional;
#endif
	*session_only = FALSE;
	if (!account_room && remote_machine != NONE && extraction_lan_guest(remote_machine))
	{
#ifdef HALO_GAME_BROWSER
		if (private_regional)
		{
			struct extraction_run const *run = VALID_INDEX(slot, NUMBEROF(extraction_runs)) ? &extraction_runs[slot] : NULL;
			boolean opened = run && run->player == player_index && run->gear.opened;
			struct delta_peer_identity identity;
			/* Keep an anonymous session's owner stable if proof arrives late.
			 * A bound private-LAN guest uses the same verified account store
			 * as native co-op. Losing proof never switches that guest to RAM. */
			if ((!opened || !run->gear.session_only) &&
				delta_peer_game_player_identity((int)remote_machine, player->network_player_data.controller_index, &identity) &&
				identity.bound)
			{
				gear_account_owner(identity.account, owner);
				return NULL;
			}
			if (opened && !run->gear.session_only)
				return "STASH UNAVAILABLE | Restore your verified Delta profile to access this account's gear.";
		}
#endif
		gear_session_owner(player_index, owner);
		*session_only = TRUE;
		return NULL;
	}
	if (!local && private_regional)
		return "DEPLOYMENT BLOCKED | A direct private LAN connection is required for this room.";
#ifdef HALO_GAME_BROWSER
	/* Hosting and joining must resolve the same verified account to the same
	 * stash. A Delta host without its bound proof waits; it must not fall
	 * back to an unrelated offline profile owner while authentication loads. */
	if (game_connection() == _game_connection_network_server && (!local || account_room))
	{
		struct delta_peer_identity identity;
		/* The distributed lookup contains remote clients only. The host's
		 * native player already carries its authoritative machine membership. */
		long machine = local ? player->network_player_data.machine_index : remote_machine;
		if (machine == NONE || !delta_peer_game_player_identity((int)machine,
			player->network_player_data.controller_index, &identity) || !identity.bound)
			return "DEPLOYMENT BLOCKED | Link your Delta account and enable Share My Profile in Delta Profile > Privacy.";
		gear_account_owner(identity.account, owner);
		return NULL;
	}
#endif
	if (local)
	{
		char directory[MAXIMUM_FILENAME_LENGTH + 1];
		if (player_ui_get_active_player_profile_index(player->local_player_index) == NONE ||
			!player_ui_get_path_to_local_player_profile_directory(player->local_player_index, directory) || !directory[0])
			return "DEPLOYMENT BLOCKED | Select a saved player profile in Settings.";
		gear_profile_owner(directory, owner);
		return NULL;
	}
	return "DEPLOYMENT BLOCKED | This session cannot verify a gear owner.";
}

static char const *extraction_resolve_owner(struct player_datum const *player, long player_index, byte owner[GEAR_ID_BYTES])
{
	boolean session_only;
	return extraction_resolve_owner_mode(player, player_index, owner, &session_only);
}

static void extraction_detach_owner(struct extraction_run *run)
{
	long player_index = run->player;
	extraction_run_close(run);
	run->player = player_index;
}

static boolean extraction_open_gear(struct extraction_run *run, struct player_datum const *player)
{
	byte owner[GEAR_ID_BYTES];
	boolean session_only;
	char const *blocked = extraction_resolve_owner_mode(player, run->player, owner, &session_only);
	if (blocked)
	{
		extraction_block(run, blocked);
		return FALSE;
	}
	/* A new account may use the same player slot while the previous
	 * deployment's inventory is still attached to its living biped.
	 * Check before opening the bank as well as before direct deployment. */
	if (run->phase == _extraction_lost && run->unit != NONE &&
		run->unit == player->unit_index && memcmp(run->owner, owner, GEAR_ID_BYTES))
	{
		extraction_tell(run, "ACCOUNT CHANGED | Respawn before using the stash or deploying.");
		return FALSE;
	}
	/* Account changes can reuse the same player datum. Close the old
	 * session before clearing its squad and operation, so a pending
	 * escape keeps the original owner's receipt and retry context. */
	if (run->gear.opened && memcmp(run->owner, owner, GEAR_ID_BYTES))
		extraction_detach_owner(run);
	else if (memcmp(run->owner, owner, GEAR_ID_BYTES))
	{
		run->squad = NONE; run->squad_operation = 0;
		run->discard_deadline = 0;
		run->stash_preview = FALSE; run->gear_browser = FALSE; run->gear_sale_at = 0;
		run->hud_bank.page = _extraction_bank_closed;
		memset(&run->report, 0, sizeof(run->report));
		run->report_page = 0; run->statistics_started = FALSE;
	}
	if (!run->gear.opened)
	{
		if (!(session_only ? gear_open_session(&run->gear, owner) : gear_open(&run->gear, owner)))
		{
			extraction_block(run, "STASH UNAVAILABLE | Gear is locked, unreadable or awaiting recovery. Retry at the terminal.");
			return FALSE;
		}
		if (session_only)
			extraction_tell(run, "LAN SESSION STASH | Recovered gear lasts until you leave or the match ends.");
		else
			extraction_reconcile_squad_escrow(&run->gear.record);
	}
	memcpy(run->owner, owner, GEAR_ID_BYTES);
	run->gear.loadout_unit = (extraction.faction_bipeds[0] != NONE || extraction.faction_bipeds[1] != NONE) ? player->unit_index : NONE;
	run->blocked = FALSE;
	return TRUE;
}

/* Damage and aircraft callbacks may run before the next per-player update. The player
 * datum can survive an account change, so check the live binding too. */
static boolean extraction_gear_owner_current(struct extraction_run const *run, struct player_datum const *player)
{
	byte owner[GEAR_ID_BYTES];
	return run->gear.opened && !memcmp(run->gear.record.owner, run->owner, GEAR_ID_BYTES) &&
		!extraction_resolve_owner(player, run->player, owner) && !memcmp(owner, run->owner, GEAR_ID_BYTES);
}

/* Native lethal damage still has an actor binding here. Script removals,
 * respawns and replica death presentation never award a personal kill. */
void extraction_npc_eliminated(long unit_index, long player_index)
{
	struct extraction_run *run;
	struct player_datum *player;
	struct unit_datum *victim;
	long slot;

	if (player_index == NONE || game_connection() == _game_connection_network_client ||
		!extraction_owns_map() || extraction.suspended) return;
	slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index);
	if (!VALID_INDEX(slot, NUMBEROF(extraction_runs))) return;
	run = &extraction_runs[slot];
	if (run->player != player_index || !run->statistics_started || !run->gear.opened ||
		run->gear.record.phase != _gear_deployed ||
		(run->phase != _extraction_deployed && run->phase != _extraction_activating && run->phase != _extraction_ready) ||
		run->npc_kills == SHORT_MAX) return;

	player = player_try_and_get(player_index);
	victim = (struct unit_datum *)object_try_and_get_and_verify_type(unit_index, _object_mask_biped);
	if (!player || player->quit_out_of_game || !victim || victim->unit.player_index != NONE ||
		!TEST_FLAG(victim->object.damage_flags, _object_dead_bit) ||
		(victim->unit.actor_index == NONE && victim->unit.swarm_actor_index == NONE) ||
		!game_team_is_enemy((short)player->team_index, victim->object.owner_team_index) ||
		player->unit_index != run->unit || !extraction_gear_owner_current(run, player)) return;

	run->npc_kills++;
	platform_log("extraction: player %08lx eliminated NPC %08lx, operation NPC kills %d",
		(unsigned long)player_index, (unsigned long)unit_index, (int)run->npc_kills);
}

static void extraction_report_stage(struct extraction_run *run, short outcome)
{
	struct extraction_report *report = &run->report;
	struct gear_record const *record = &run->gear.record;
	struct player_datum *player;
	short index;
	if (report->staged && !memcmp(report->run, run->gear.run, GEAR_ID_BYTES)) return;
	memset(report, 0, sizeof(*report)); run->report_page = 0;
	if ((outcome == _gear_escaped && record->phase != _gear_escrow) ||
		(outcome == _gear_lost && record->phase != _gear_deployed)) return;
	report->staged = TRUE; report->outcome = outcome;
	report->mission = outcome == _gear_escaped && record->escrow_reward == _gear_reward_objectives;
	report->balance_before = record->credits;
	memcpy(report->run, run->gear.run, GEAR_ID_BYTES);
	report->weapon_count = outcome == _gear_escaped ? record->escrow_count : record->reserved_count;
	memcpy(report->grenades, outcome == _gear_escaped ? record->escrow_grenades : record->reserved_grenades, sizeof(report->grenades));
	for (index = 0; index < report->weapon_count; index++)
		report->weapons[index] = (outcome == _gear_escaped ? record->escrow[index] : record->reserved[index]).equipment;
	player = player_try_and_get(run->player);
	if (player && run->statistics_started && run->start_kills >= 0 && run->start_deaths >= 0 &&
		player->statistics.kills[0] >= run->start_kills && player->statistics.deaths >= run->start_deaths)
	{
		report->statistics = TRUE;
		report->kills = (short)MIN(SHORT_MAX, player->statistics.kills[0] - run->start_kills + run->npc_kills);
		report->deaths = player->statistics.deaths - run->start_deaths;
	}
}

static void extraction_lose_run(struct extraction_run *run)
{
	/* An aircraft still waits on a connected passenger's unresolved loss. */
	run->phase = _extraction_losing;
	run->booked_fare = 0;
	run->ride_boarded = FALSE;
	run->activation_ticks = 0;
	run->retry_tick = game_time_get();
	extraction_report_stage(run, _gear_lost);
	if (gear_lose(&run->gear))
	{
		if (run->report.staged && run->report.outcome == _gear_lost &&
			!memcmp(run->report.run, run->gear.run, GEAR_ID_BYTES)) run->report.ready = TRUE;
		run->phase = _extraction_lost;
		run->dropship = NONE;
		run->blocked = FALSE;
		extraction_tell(run, extraction.survival ?
			"RUN LOST | Deployed gear lost. Remaining stash is safe; respawn follows the encounter's shared lives." :
			"RUN LOST | Deployed gear lost. Your remaining stash is safe. Return to the hub to redeploy.");
	}
	else extraction_block(run, "LOSS SETTLEMENT PENDING | Redeployment waits for the stash write to complete.");
}

boolean extraction_respawn_after_loss(void)
{
	short index;
	if (!extraction_owns_map() || !players_are_all_dead()) return FALSE;
	for (index = 0; index < NUMBEROF(extraction_runs); index++)
		if (extraction_runs[index].phase == _extraction_deployed || extraction_runs[index].phase == _extraction_activating ||
			extraction_runs[index].phase == _extraction_ready) extraction_lose_run(&extraction_runs[index]);
	players_respawn_at_start();
	return TRUE;
}

static short extraction_zone_for_faction(short faction)
{
	if (VALID_INDEX(faction, 2) && extraction.dropship_zones[faction] != NONE)
		return extraction.dropship_zones[faction];
	return extraction.zone;
}

static short extraction_transport_return_zone(short faction)
{
	return VALID_INDEX(faction, NUMBEROF(extraction.dropship_return_zones)) &&
		extraction.dropship_return_zones[faction] != NONE
		? extraction.dropship_return_zones[faction] : extraction.return_zone;
}

/* Qualify the live field control before using any coordinates in its region. */
static boolean extraction_field_control_in_region(short call, long object)
{
	short bsp;
	long control;
	if (!scenario_uses_regional_gameplay(global_scenario))
		return TRUE;
	if (call == NONE)
		return FALSE;
	bsp = object_get_regional_bsp(object);
	control = object_index_from_name_index(call);
	return bsp != NONE && control != NONE && object_get_regional_bsp(control) == bsp;
}

static boolean extraction_in_field_volume(short zone, short call, long object)
{
	return zone != NONE && scenario_trigger_volume_test_object(zone, object) &&
		extraction_field_control_in_region(call, object);
}

static boolean extraction_at_call_zone(short faction, long object)
{
	short call = VALID_INDEX(faction, 2) && extraction.dropship_zones[faction] != NONE ?
		extraction.dropship_activate_names[faction] : extraction.activate_name;
	return extraction_in_field_volume(extraction_zone_for_faction(faction), call, object);
}

static boolean extraction_at_ground_zone(short faction, long object)
{
	return VALID_INDEX(faction, 2) && extraction_in_field_volume(extraction.ground_zones[faction],
		extraction.ground_calls[faction], object);
}

static boolean extraction_in_owned_volume(short zone, short bsp, long object)
{
	return zone != NONE && (bsp == NONE || object_get_regional_bsp(object) == bsp) &&
		scenario_trigger_volume_test_object(zone, object);
}

static boolean extraction_in_hub_volume(short return_zone, long object)
{
	short faction;
	if (return_zone == NONE || !scenario_trigger_volume_test_object(return_zone, object) ||
		extraction_in_field_volume(extraction.zone, extraction.activate_name, object))
		return FALSE;
	for (faction = 0; faction < 2; faction++)
		if (extraction_at_ground_zone(faction, object) ||
			extraction_in_field_volume(extraction.dropship_zones[faction],
			extraction.dropship_activate_names[faction], object)) return FALSE;
	return TRUE;
}

static boolean extraction_in_faction_hub(short faction, long object)
{
	short bsp = extraction.faction_hub_bsps[faction];

	return (bsp == NONE || object_get_regional_bsp(object) == bsp) &&
		extraction_in_hub_volume(extraction.faction_hubs[faction], object);
}

static boolean extraction_at_hub(long object)
{
	if (extraction.separate_hubs)
		return extraction_in_faction_hub(0, object) || extraction_in_faction_hub(1, object);
	return extraction_in_hub_volume(extraction.return_zone, object);
}

static boolean extraction_transport_at_return(short faction, long ship)
{
	/* Regional return pads belong to the faction's authored hub BSP. */
	short bsp = extraction.faction_hub_bsps[faction];

	return (bsp == NONE || object_get_regional_bsp(ship) == bsp) &&
		extraction_in_hub_volume(extraction_transport_return_zone(faction), ship);
}

static boolean extraction_transport_at_field(short faction, long ship)
{
	short return_zone = extraction_transport_return_zone(faction);
	short hub_bsp = extraction.faction_hub_bsps[faction];

	return extraction_at_call_zone(faction, ship) &&
		!extraction_in_owned_volume(extraction.return_zone, hub_bsp, ship) &&
		(!extraction.separate_hubs ||
		 (!extraction_in_owned_volume(extraction.faction_hubs[0], extraction.faction_hub_bsps[0], ship) &&
		  !extraction_in_owned_volume(extraction.faction_hubs[1], extraction.faction_hub_bsps[1], ship))) &&
		(return_zone == extraction.return_zone || !extraction_in_owned_volume(return_zone, hub_bsp, ship));
}

/* HaloScript declarations opt in to native hover at a transfer site. */
static boolean extraction_bind_hover(struct scenario const *scenario, char const *name, boolean allowed, boolean *enabled)
{
	short index;
	*enabled = FALSE;
	for (index = 0; index < MIN(scenario->hs_scripts.count, SHORT_MAX); index++)
	{
		struct hs_script const *script = TAG_BLOCK_GET_ELEMENT(&scenario->hs_scripts, index, struct hs_script);
		if (strcmp(script->name, name)) continue;
		if (*enabled || !allowed || script->script_type != _hs_script_static ||
			script->return_type != _hs_type_boolean) return FALSE;
		*enabled = TRUE;
	}
	return TRUE;
}

/* Resolve the authored object in the scenario. A regional control's live
 * datum may be absent until the player reaches its BSP. */
static boolean extraction_control_placement_in_bsp(struct scenario_object_datum const *placement, short bsp)
{
	struct structure_bsp const *structure;

	if (bsp == NONE)
		return TRUE;
	if (!VALID_INDEX(bsp, MAXIMUM_STRUCTURE_BSPS_PER_SCENARIO))
		return FALSE;
	if (placement->on_bsp_flags)
		return placement->on_bsp_flags == FLAG(bsp);
	/* Native MCC control rows can leave their BSP mask unset. Check the
	 * placement against the hub's scene without switching the host view. */
	structure = scenario_structure_bsp_try_and_get(bsp);
	if (!structure)
		structure = scenario_structure_bsp_preview(bsp, TRUE);
	return structure && scenario_structure_bsp_contains_placement(structure, &placement->position);
}

static boolean extraction_authored_control(short index, short volume, short bsp)
{
	struct scenario_object_name const *name;
	struct scenario_object_datum const *placement;
	struct scenario_device_datum const *device;
	struct scenario_object_palette_entry const *entry;
	struct tag_block *placements, *palette;
	char const *path;
	long size, definition;
	short faction, squad;

	if (!VALID_INDEX(index, global_scenario->object_names.count) || volume == NONE) return FALSE;
	name = TAG_BLOCK_GET_ELEMENT(&global_scenario->object_names, index, struct scenario_object_name);
	if (name->runtime_object_type != _object_type_control) return FALSE;
	placements = scenario_get_object_type_scenario_datums(global_scenario, _object_type_control, &size);
	palette = scenario_get_object_type_scenario_palette(global_scenario, _object_type_control);
	if (!VALID_INDEX(name->runtime_scenario_datum_index, placements->count)) return FALSE;
	placement = tag_block_get_element_with_size(placements, name->runtime_scenario_datum_index, size);
	if (placement->name_index != index ||
		!extraction_control_placement_in_bsp(placement, bsp) ||
		TEST_FLAG(placement->placement_flags, _scenario_object_placement_not_automatic_bit) ||
		!VALID_INDEX(placement->palette_entry_index, palette->count) ||
		!scenario_trigger_volume_test_point(volume, &placement->position)) return FALSE;
	entry = TAG_BLOCK_GET_ELEMENT(palette, placement->palette_entry_index, struct scenario_object_palette_entry);
	device = control_scenario_device_data((struct scenario_control_datum const *)placement);
	for (faction = 0; faction < 2; faction++)
	{
		short groups[] = {extraction.dropship_boarding_groups[faction], extraction.dropship_landing_groups[faction],
			extraction.dropship_call_groups[faction]};
		short group;
		for (group = 0; group < NUMBEROF(groups); group++)
			if (groups[group] != NONE && (device->power_group_index == groups[group] ||
				device->position_group_index == groups[group])) return FALSE;
	}
	for (squad = 0; squad < NUMBEROF(extraction.squads); squad++)
		if (extraction.squads[squad].ready_group != NONE &&
			(device->power_group_index == extraction.squads[squad].ready_group ||
			 device->position_group_index == extraction.squads[squad].ready_group)) return FALSE;
	definition = entry->reference.index;
	path = definition != NONE ? tag_get_name(definition) : NULL;
	return path && tag_loaded(CONTROL_DEFINITION_TAG, path) == definition &&
		control_definition_get(definition)->control.triggers_when == 0;
}

static boolean extraction_field_use_authored(short index)
{
	struct scenario_object_name const *name;
	struct scenario_object_datum const *placement;
	struct tag_block *placements;
	long size;

	if (!VALID_INDEX(index, global_scenario->object_names.count)) return FALSE;
	name = TAG_BLOCK_GET_ELEMENT(&global_scenario->object_names, index, struct scenario_object_name);
	if (name->runtime_object_type != _object_type_control) return FALSE;
	placements = scenario_get_object_type_scenario_datums(global_scenario, _object_type_control, &size);
	if (!VALID_INDEX(name->runtime_scenario_datum_index, placements->count)) return FALSE;
	placement = tag_block_get_element_with_size(placements, name->runtime_scenario_datum_index, size);
	return placement->name_index == index && TEST_FLAG(
		control_scenario_device_data((struct scenario_control_datum const *)placement)->flags,
		_scenario_device_not_usable_bit);
}

static boolean extraction_ground_route_bound(short faction)
{
	short call = extraction.ground_calls[faction], zone = extraction.ground_zones[faction];
	struct scenario_object_name const *name;
	struct scenario_object_datum const *placement;
	struct tag_block *placements;
	long size;
	short side;

	if (!extraction_authored_control(call, zone, NONE))
		return FALSE;
	name = TAG_BLOCK_GET_ELEMENT(&global_scenario->object_names, call, struct scenario_object_name);
	placements = scenario_get_object_type_scenario_datums(global_scenario, _object_type_control, &size);
	placement = tag_block_get_element_with_size(placements, name->runtime_scenario_datum_index, size);
	for (side = 0; side < 2; side++)
		if (scenario_trigger_volume_test_point(extraction.faction_hubs[side], &placement->position))
			return FALSE;
	return TRUE;
}

/* A regional aircraft need not have a live object until its BSP is occupied. */
static boolean extraction_authored_dropship(short index, short home_bsp)
{
	struct scenario_object_name const *name;
	struct tag_block *placements, *palette;
	struct scenario_object_datum const *placement;
	struct scenario_object_palette_entry const *entry;
	char const *path;
	long size;

	if (!VALID_INDEX(index, global_scenario->object_names.count)) return FALSE;
	name = TAG_BLOCK_GET_ELEMENT(&global_scenario->object_names, index, struct scenario_object_name);
	if (name->runtime_object_type != _object_type_vehicle) return FALSE;
	placements = scenario_get_object_type_scenario_datums(global_scenario, _object_type_vehicle, &size);
	if (!VALID_INDEX(name->runtime_scenario_datum_index, placements->count)) return FALSE;
	placement = tag_block_get_element_with_size(placements, name->runtime_scenario_datum_index, size);
	palette = scenario_get_object_type_scenario_palette(global_scenario, _object_type_vehicle);
	if (placement->name_index != index || !VALID_INDEX(placement->palette_entry_index, palette->count)) return FALSE;
	/* Regional named creation follows the compiled single-BSP mask. */
	if (!VALID_INDEX(home_bsp, MAXIMUM_STRUCTURE_BSPS_PER_SCENARIO) ||
		!VALID_INDEX(home_bsp, global_scenario->structure_bsp_references.count) ||
		placement->on_bsp_flags != FLAG(home_bsp)) return FALSE;
	entry = TAG_BLOCK_GET_ELEMENT(palette, placement->palette_entry_index, struct scenario_object_palette_entry);
	path = entry->reference.index != NONE ? tag_get_name(entry->reference.index) : NULL;
	return path && tag_loaded(VEHICLE_DEFINITION_TAG, path) == entry->reference.index;
}

/* Both regional flight controllers depend on these host-published signals.
 * Solo maps may still use their existing optional signals or timed routes. */
static boolean extraction_regional_transport_bound(short faction)
{
	return extraction.dropship_boarding_groups[faction] != NONE &&
		extraction.dropship_call_groups[faction] != NONE &&
		extraction.dropship_landing_groups[faction] != NONE &&
		extraction.dropship_zones[faction] != NONE &&
		extraction.dropship_activate_names[faction] != NONE &&
		extraction_authored_dropship(extraction.dropship_names[faction], extraction.faction_hub_bsps[faction]);
}

static boolean extraction_validate_native_starts(boolean regional)
{
	short index, faction;
	unsigned short populated_hubs = 0;

	extraction.faction_hub_bsps[0] = extraction.faction_hub_bsps[1] = NONE;
	if (global_scenario->players.count <= 0 || global_scenario->players.count > SHORT_MAX ||
		(regional && !extraction.separate_hubs))
		return FALSE;

	for (index = 0; index < global_scenario->players.count; index++)
	{
		struct player_starting_location const *start = TAG_BLOCK_GET_ELEMENT(&global_scenario->players,
			index, struct player_starting_location);
		unsigned short hubs = extraction_start_hubs(start);

		if (hubs == (FLAG(0) | FLAG(1)))
			return FALSE;
		if (regional)
		{
			short bsp = start->structure_bsp_reference_index;
			if (!hubs)
				continue; /* Ordinary multiplayer starts are outside the operation. */
			faction = hubs == FLAG(0) ? 0 : 1;
			if (!VALID_INDEX(bsp, global_scenario->structure_bsp_references.count) ||
				(extraction.faction_hub_bsps[faction] != NONE && extraction.faction_hub_bsps[faction] != bsp))
				return FALSE;
			extraction.faction_hub_bsps[faction] = bsp;
		}
		populated_hubs |= hubs;
		if ((extraction.separate_hubs ? !hubs :
			 !scenario_trigger_volume_test_point(extraction.return_zone, &start->position)) ||
			(extraction.zone != NONE && scenario_trigger_volume_test_point(extraction.zone, &start->position)))
			return FALSE;
		for (faction = 0; faction < 2; faction++)
			if (extraction.dropship_zones[faction] != NONE &&
				scenario_trigger_volume_test_point(extraction.dropship_zones[faction], &start->position))
				return FALSE;
	}
	return (extraction.faction_hubs[0] == NONE && extraction.faction_hubs[1] == NONE) ||
		(populated_hubs == (FLAG(0) | FLAG(1)) &&
		 extraction.faction_names[0] != NONE && extraction.faction_names[1] != NONE);
}

static short extraction_guidance_binding(char const *name)
{
	short binding = NONE;
	long index;
	for (index = 0; index < MIN(global_scenario->cutscene_flags.count, SHORT_MAX); index++)
	{
		struct scenario_cutscene_flag const *flag =
			TAG_BLOCK_GET_ELEMENT(&global_scenario->cutscene_flags, index, struct scenario_cutscene_flag);
		if (strcmp(flag->name, name)) continue;
		if (binding != NONE) return NONE;
		binding = index;
	}
	return binding;
}

static void extraction_bind_guidance(void)
{
	static char const *const names[2][NUMBER_OF_EXTRACTION_GUIDANCE_FLAGS] = {
		{ "gs_unsc_deploy", "gs_unsc_resupply", "gs_unsc_ground_call", "gs_unsc_bank" },
		{ "gs_cov_deploy", "gs_cov_resupply", "gs_cov_ground_call", "gs_cov_bank" }
	};
	static char const *const factions[] = { "unsc", "cov" };
	static char const *const routes[] = { "exit", "return" };
	boolean bound = FALSE;
	short faction, stage, route;

	for (faction = 0; faction < 2; faction++)
	{
		for (stage = 0; stage < NUMBER_OF_EXTRACTION_GUIDANCE_FLAGS; stage++)
		{
			short binding = extraction_guidance_binding(names[faction][stage]);
			extraction.guidance_flags[faction][stage] = binding;
			bound |= binding != NONE;
		}

		for (route = 0; route < NUMBER_OF_EXTRACTION_GUIDANCE_ROUTES; route++)
		{
			byte *count = &extraction.guidance_route_counts[faction][route];
			for (*count = 0; *count < EXTRACTION_GUIDANCE_ROUTE_FLAGS; (*count)++)
			{
				char name[32];
				short binding;
				snprintf(name, sizeof(name), "gs_%s_%s_%02d", factions[faction], routes[route], *count + 1);
				binding = extraction_guidance_binding(name);
				if (binding == NONE) break;
				extraction.guidance_routes[faction][route][*count] = binding;
			}
			bound |= *count > 0;
		}
	}
	if (bound || extraction.separate_hubs) extraction.guidance_arrow = find_nav_point("default");
}

/* Reserved encounters belong only to vacant human squad slots. They must
 * be script-spawned and separate from the region loot/encounter rolls. */
static boolean extraction_encounter_in_pool(long row)
{
	short region;
	for (region = 0; region < extraction.pools.region_count; region++)
	{
		struct extraction_pool_region const *pool = &extraction.pools.regions[region];
		short index;
		for (index = 0; index < pool->encounter_count; index++)
			if (extraction.pools.encounter_rows[pool->encounter_first + index] == row)
				return TRUE;
	}
	return FALSE;
}

static void extraction_bind_vacant_squads(void)
{
	short squad;
	for (squad = 0; squad < NUMBEROF(extraction.squads); squad++)
	{
		long row, match = NONE;
		char name[TAG_STRING_LENGTH + 1];
		if (extraction.squads[squad].name == NONE) continue;
		snprintf(name, sizeof(name), "extraction_squad_%02d_bots", squad + 1);
		for (row = 0; row < MIN(global_scenario->ai_encounters.count, SHORT_MAX); row++)
		{
			struct encounter_definition const *encounter = TAG_BLOCK_GET_ELEMENT(
				&global_scenario->ai_encounters, row, struct encounter_definition);
			if (strncmp(name, encounter->name, sizeof(encounter->name))) continue;
			if (match != NONE || !encounter->squads.count ||
				!TEST_FLAG(encounter->flags, _encounter_not_initially_created_bit) ||
				TEST_FLAG(encounter->flags, _encounter_respawn_enabled_bit) ||
				!VALID_INDEX(encounter->runtime_structure_bsp_reference_index,
					MIN(global_scenario->structure_bsp_references.count, MAXIMUM_STRUCTURE_BSPS_PER_SCENARIO)) ||
				extraction_encounter_in_pool(row))
			{
				platform_log("extraction: refused ambiguous or independently managed bot encounter %s", name);
				match = NONE;
				break;
			}
			match = row;
		}
		extraction.squads[squad].bot_encounter = (short)match;
	}
}

static void extraction_bind(void)
{
	short index, faction, squad;
	boolean unique = TRUE, ground_routes = FALSE;
	boolean regional = scenario_uses_regional_gameplay(global_scenario);
	struct control_datum *deploy = NULL, *activate = NULL, *loadout = NULL, *debrief = NULL;
	struct control_datum *choices[2] = {NULL, NULL};
	struct control_datum *faction_calls[2] = {NULL, NULL};

	extraction.bound = TRUE;
	extraction.admitted = FALSE;
	extraction.separate_hubs = FALSE;
	extraction.evacuation = FALSE;
	extraction.guidance_arrow = NONE;
	memset(extraction.guidance_flags, NONE, sizeof(extraction.guidance_flags));
	extraction.lan_session_gear = !config_boolean("network.online");
#ifdef HALO_GAME_BROWSER
	/* A verified regional preview is a private LAN room, including when the
	 * global online setting stays enabled. It uses local and session owners. */
	extraction.lan_session_gear = extraction.regional_receipt_valid ||
		(extraction.lan_session_gear && !delta_peer_game_on_delta());
#endif
	for (squad = 0; squad < NUMBEROF(extraction.squads); squad++)
		extraction.squads[squad].name = extraction.squads[squad].ready_group = extraction.squads[squad].bot_encounter = NONE;
	extraction.deploy_name = extraction.activate_name = extraction.loadout_name = extraction.debrief_name = NONE;
	extraction.ground_calls[0] = extraction.ground_calls[1] = NONE;
	extraction.ground_zones[0] = extraction.ground_zones[1] = NONE;
	extraction.dropship_names[0] = extraction.dropship_names[1] = NONE;
	extraction.dropship_activate_names[0] = extraction.dropship_activate_names[1] = NONE;
	extraction.dropship_zones[0] = extraction.dropship_zones[1] = NONE;
	extraction.dropship_return_zones[0] = extraction.dropship_return_zones[1] = NONE;
	extraction.dropship_boarding_groups[0] = extraction.dropship_boarding_groups[1] = NONE;
	extraction.dropship_call_groups[0] = extraction.dropship_call_groups[1] = NONE;
	extraction.dropship_landing_groups[0] = extraction.dropship_landing_groups[1] = NONE;
	extraction.dropship_evacuating[0] = extraction.dropship_evacuating[1] = NONE;
	extraction.dropship_banked[0] = extraction.dropship_banked[1] = NONE;
	extraction.dropship_completed[0] = extraction.dropship_completed[1] = NONE;
	extraction.faction_names[0] = extraction.faction_names[1] = NONE;
	extraction.faction_profiles[0] = extraction.faction_profiles[1] = NONE;
	extraction.faction_hubs[0] = extraction.faction_hubs[1] = NONE;
	extraction.faction_arrival_staging[0] = extraction.faction_arrival_staging[1] = NONE;
	memset(extraction.hub_controls, NONE, sizeof(extraction.hub_controls));
	extraction.faction_bipeds[0] = extraction.faction_bipeds[1] = NONE;
	extraction.zone = extraction.return_zone = NONE;
	if (!extraction.survival && extraction_host_firefight_requested())
	{
		extraction_notice("Extraction unavailable: disable the built-in Firefight director. Authored native AI scripts can keep running.");
		return;
	}
	/* These bindings use native short indices. Refuse ambiguity instead of
	   owning a campaign whose terminals/volumes cannot identify one action. */
	if (global_scenario->object_names.count > SHORT_MAX || global_scenario->trigger_volumes.count > SHORT_MAX)
		goto finished;
	for (index = 0; index < global_scenario->object_names.count; index++)
	{
		struct scenario_object_name *name = TAG_BLOCK_GET_ELEMENT(
			&global_scenario->object_names, index, struct scenario_object_name);
		if (!extraction.survival)
			for (squad = 0; squad < NUMBEROF(extraction.squads); squad++)
			{
				char choice[32];
				snprintf(choice, sizeof(choice), "extraction_squad_%02d", squad + 1);
				if (!strcmp(name->name, choice))
				{
					if (extraction.squads[squad].name != NONE) unique = FALSE;
					extraction.squads[squad].name = index;
				}
			}

		for (faction = 0; faction < 2; faction++)
		{
			short service;
			for (service = 0; service < NUMBER_OF_EXTRACTION_HUB_CONTROLS; service++)
				if (!extraction.survival && !strcmp(name->name, extraction_hub_control_names[faction][service]))
				{
					if (extraction.hub_controls[faction][service] != NONE) unique = FALSE;
					extraction.hub_controls[faction][service] = index;
					extraction.separate_hubs = TRUE;
				}
			if (!strcmp(name->name, faction ? "extraction_covenant_body" : "extraction_unsc_body"))
			{
				long size;
				struct tag_block *placements, *palette;
				struct scenario_object_datum *body;
				struct scenario_object_palette_entry *entry;
				char const *path;
				if (extraction.faction_bipeds[faction] != NONE || name->runtime_object_type != _object_type_biped)
				{ unique = FALSE; continue; }
				placements = scenario_get_object_type_scenario_datums(global_scenario, _object_type_biped, &size);
				palette = scenario_get_object_type_scenario_palette(global_scenario, _object_type_biped);
				if (!VALID_INDEX(name->runtime_scenario_datum_index, placements->count)) { unique = FALSE; continue; }
				body = tag_block_get_element_with_size(placements, name->runtime_scenario_datum_index, size);
				if (body->name_index != index || !TEST_FLAG(body->placement_flags, _scenario_object_placement_not_automatic_bit) ||
					!VALID_INDEX(body->palette_entry_index, palette->count)) { unique = FALSE; continue; }
				entry = TAG_BLOCK_GET_ELEMENT(palette, body->palette_entry_index, struct scenario_object_palette_entry);
				if (entry->reference.index == NONE) { unique = FALSE; continue; }
				path = tag_get_name(entry->reference.index);
				if (!path || tag_loaded(BIPED_DEFINITION_TAG, path) != entry->reference.index) { unique = FALSE; continue; }
				extraction.faction_bipeds[faction] = entry->reference.index;
				extraction.faction_variants[faction] = body->variant_number;
			}
			if (!strcmp(name->name, faction ? "extraction_covenant" : "extraction_unsc"))
			{
				if (extraction.faction_names[faction] != NONE) unique = FALSE;
				extraction.faction_names[faction] = index;
			}
			if (regional && !extraction.survival && !strcmp(name->name, extraction_ground_call_names[faction]))
			{
				if (extraction.ground_calls[faction] != NONE) unique = FALSE;
				extraction.ground_calls[faction] = index;
				ground_routes = TRUE;
			}
			if (!strcmp(name->name, faction ? "extraction_spirit_activate" : "extraction_pelican_activate"))
			{
				if (extraction.dropship_activate_names[faction] != NONE) unique = FALSE;
				extraction.dropship_activate_names[faction] = index;
			}
			if (!strcmp(name->name, faction ? "extraction_spirit" : "extraction_pelican"))
			{
				if (extraction.dropship_names[faction] != NONE || name->runtime_object_type != _object_type_vehicle)
					unique = FALSE;
				extraction.dropship_names[faction] = index;
			}
		}

		if (!strcmp(name->name, "extraction_deploy"))
		{
			if (extraction.deploy_name != NONE)
				unique = FALSE;
			extraction.deploy_name = index;
		}
		else if (!strcmp(name->name, "extraction_loadout"))
		{
			if (extraction.loadout_name != NONE) unique = FALSE;
			extraction.loadout_name = index;
		}
		else if (!strcmp(name->name, "extraction_debrief"))
		{
			if (extraction.debrief_name != NONE) unique = FALSE;
			extraction.debrief_name = index;
		}
		else if (!strcmp(name->name, "extraction_activate"))
		{
			if (extraction.activate_name != NONE)
				unique = FALSE;
			extraction.activate_name = index;
		}
	}
	for (faction = 0; faction < 2; faction++)
	{
		if (!device_group_find_named(faction ? "extraction_spirit_boarded" : "extraction_pelican_boarded",
			&extraction.dropship_boarding_groups[faction]) ||
			(extraction.dropship_boarding_groups[faction] != NONE && extraction.dropship_names[faction] == NONE)) unique = FALSE;
		if (!device_group_find_named(faction ? "extraction_spirit_landed" : "extraction_pelican_landed",
			&extraction.dropship_landing_groups[faction]) ||
			(extraction.dropship_landing_groups[faction] != NONE && extraction.dropship_names[faction] == NONE)) unique = FALSE;
		if (!device_group_find_named(faction ? "extraction_spirit_called" : "extraction_pelican_called",
			&extraction.dropship_call_groups[faction]) ||
			(extraction.dropship_call_groups[faction] != NONE && extraction.dropship_names[faction] == NONE)) unique = FALSE;
	}
	if (!extraction.survival)
		for (squad = 0; squad < NUMBEROF(extraction.squads); squad++)
		{
			char group[32];
			if (extraction.squads[squad].name != NONE)
			{
				snprintf(group, sizeof(group), "sq%02d_title", squad + 1);
				hud_messaging_named_notice(group, extraction.squads[squad].title, sizeof(extraction.squads[squad].title));
				snprintf(group, sizeof(group), "sq%02d_brief", squad + 1);
				hud_messaging_named_notice(group, extraction.squads[squad].briefing, sizeof(extraction.squads[squad].briefing));
			}
			snprintf(group, sizeof(group), "extraction_squad_%02d_ready", squad + 1);
			if (!device_group_find_named(group, &extraction.squads[squad].ready_group) ||
				(extraction.squads[squad].ready_group != NONE && extraction.squads[squad].name == NONE)) unique = FALSE;
		}
	if (extraction.faction_names[0] != NONE || extraction.faction_names[1] != NONE)
	{
		if (global_scenario->starting_profiles.count > SHORT_MAX) goto finished;
		for (index = 0; index < global_scenario->starting_profiles.count; index++)
		{
			struct scenario_starting_profile *profile = TAG_BLOCK_GET_ELEMENT(
				&global_scenario->starting_profiles, index, struct scenario_starting_profile);
			for (faction = 0; faction < 2; faction++)
				if (!strcmp(profile->name, faction ? "extraction_covenant" : "extraction_unsc"))
				{
					if (extraction.faction_profiles[faction] != NONE) unique = FALSE;
					extraction.faction_profiles[faction] = index;
				}
		}
	}
	for (index = 0; index < global_scenario->trigger_volumes.count; index++)
	{
		struct scenario_trigger_volume *volume = TAG_BLOCK_GET_ELEMENT(
			&global_scenario->trigger_volumes, index, struct scenario_trigger_volume);

		for (faction = 0; faction < 2; faction++)
		{
			if (!extraction.survival &&
				!strcmp(volume->name, faction ? "extraction_covenant_hub" : "extraction_unsc_hub"))
			{
				if (extraction.faction_hubs[faction] != NONE || volume->type != _scenario_trigger_volume_type_oriented)
					unique = FALSE;
				extraction.faction_hubs[faction] = index;
			}
			else if (regional && !extraction.survival &&
				!strcmp(volume->name, faction ? "extraction_cov_arrival" : "extraction_unsc_arrival"))
			{
				if (extraction.faction_arrival_staging[faction] != NONE ||
					volume->type != _scenario_trigger_volume_type_oriented)
					unique = FALSE;
				extraction.faction_arrival_staging[faction] = index;
			}
			else if (regional && !extraction.survival && !strcmp(volume->name, extraction_ground_zone_names[faction]))
			{
				if (extraction.ground_zones[faction] != NONE || volume->type != _scenario_trigger_volume_type_oriented)
					unique = FALSE;
				extraction.ground_zones[faction] = index;
				ground_routes = TRUE;
			}
			else if (!strcmp(volume->name, faction ? "extraction_spirit_zone" : "extraction_pelican_zone"))
			{
				if (extraction.dropship_zones[faction] != NONE) unique = FALSE;
				extraction.dropship_zones[faction] = index;
			}
			else if (extraction.dropship_names[faction] != NONE &&
				!strcmp(volume->name, faction ? "spirit_return" : "pelican_return"))
			{
				if (extraction.dropship_return_zones[faction] != NONE) unique = FALSE;
				extraction.dropship_return_zones[faction] = index;
			}
		}

		if (!strcmp(volume->name, "extraction_zone"))
		{
			if (extraction.zone != NONE)
				unique = FALSE;
			extraction.zone = index;
		}
		else if (!strcmp(volume->name, "extraction_return"))
		{
			if (extraction.return_zone != NONE)
				unique = FALSE;
			extraction.return_zone = index;
		}
	}
	for (faction = 0; faction < 2; faction++)
	{
		boolean has_landing_binding = extraction.dropship_names[faction] != NONE &&
			extraction.dropship_landing_groups[faction] != NONE;
		if (!extraction_bind_hover(global_scenario, faction ? "gs_spirit_hover_field" : "gs_pelican_hover_field",
			has_landing_binding, &extraction.dropship_hover_transfer[faction])) unique = FALSE;
		if (!extraction_bind_hover(global_scenario, faction ? "gs_spirit_hover_home" : "gs_pelican_hover_home",
			has_landing_binding && extraction.dropship_return_zones[faction] != NONE &&
			extraction.dropship_boarding_groups[faction] != NONE,
			&extraction.dropship_hover_home[faction])) unique = FALSE;
		if (extraction.pools.fares[faction] && (!has_landing_binding ||
			extraction.dropship_boarding_groups[faction] == NONE || extraction.dropship_zones[faction] == NONE ||
			extraction.dropship_return_zones[faction] == NONE ||
			extraction.dropship_return_zones[faction] == extraction.dropship_zones[faction]))
		{
			platform_log("Extraction passenger fare %d needs a named ship, distinct home and field zones, boarding and landing groups.", faction);
			unique = FALSE;
		}
		else if (extraction.pools.fares[faction])
			platform_log("Extraction passenger route %s to %s costs %lu credits on occupied arrival.",
				faction ? "Spirit" : "Pelican", extraction.pools.destinations[faction], extraction.pools.fares[faction]);
	}
	deploy = extraction.deploy_name != NONE ? control_try_and_get(object_index_from_name_index(extraction.deploy_name)) : NULL;
	activate = extraction.activate_name != NONE ? control_try_and_get(object_index_from_name_index(extraction.activate_name)) : NULL;
	loadout = extraction.loadout_name != NONE ? control_try_and_get(object_index_from_name_index(extraction.loadout_name)) : NULL;
	debrief = extraction.debrief_name != NONE ? control_try_and_get(object_index_from_name_index(extraction.debrief_name)) : NULL;
	/* Match Spark's native touched-by-player tag requirement. Other trigger
	   kinds never reach extraction_control_touched through control_touched. */
	extraction.admitted = unique && game_engine_extraction_pools_valid() && extraction_validate_native_starts(regional);
	if (extraction.separate_hubs)
	{
		if (extraction.deploy_name != NONE || extraction.loadout_name != NONE || extraction.debrief_name != NONE)
			extraction.admitted = FALSE;
		for (faction = 0; faction < 2; faction++)
		{
			short service;
			for (service = 0; service < NUMBER_OF_EXTRACTION_HUB_CONTROLS; service++)
			{
				short service_name = extraction.hub_controls[faction][service];
				if ((service == _extraction_hub_deploy_control || service_name != NONE) &&
					!extraction_authored_control(service_name, extraction.faction_hubs[faction], extraction.faction_hub_bsps[faction]))
					extraction.admitted = FALSE;
			}
			if (extraction.dropship_names[faction] != NONE && extraction.dropship_return_zones[faction] == NONE)
				extraction.admitted = FALSE;
		}
	}
	else
		extraction.admitted = extraction.admitted && extraction.return_zone != NONE && deploy &&
			control_definition_get(deploy->definition_index)->control.triggers_when == 0;
	if (extraction.activate_name != NONE || extraction.zone != NONE)
	{
		if (extraction.zone == NONE || !activate || activate == deploy ||
			control_definition_get(activate->definition_index)->control.triggers_when != 0) extraction.admitted = FALSE;
	}
	else if (!ground_routes && extraction.dropship_names[0] == NONE && extraction.dropship_names[1] == NONE)
		extraction.admitted = FALSE;
	for (faction = 0; faction < 2; faction++)
	{
		short call_name = extraction.dropship_activate_names[faction];
		short zone = extraction.dropship_zones[faction];
		if (call_name != NONE)
			faction_calls[faction] = control_try_and_get(object_index_from_name_index(call_name));
		if (extraction.dropship_names[faction] != NONE && !activate && call_name == NONE)
			extraction.admitted = FALSE;
		if (call_name != NONE || zone != NONE)
		{
			struct control_datum *call = faction_calls[faction];
			if (extraction.separate_hubs)
			{
				if (extraction.dropship_names[faction] == NONE || !extraction_authored_control(call_name, zone, NONE))
					extraction.admitted = FALSE;
			}
			else if (!call || call->object.name_index != call_name || zone == NONE || extraction.dropship_names[faction] == NONE ||
				call == deploy || call == activate || call == loadout || call == debrief ||
				(faction && call == faction_calls[0]) ||
				control_definition_get(call->definition_index)->control.triggers_when != 0 ||
				!scenario_trigger_volume_test_point(zone, &call->object.position)) extraction.admitted = FALSE;
		}
	}
	if (extraction.loadout_name != NONE && (!loadout || loadout == deploy || loadout == activate ||
		control_definition_get(loadout->definition_index)->control.triggers_when != 0)) extraction.admitted = FALSE;
	if (extraction.debrief_name != NONE && (!debrief || debrief == deploy || debrief == activate || debrief == loadout ||
		control_definition_get(debrief->definition_index)->control.triggers_when != 0)) extraction.admitted = FALSE;
	for (faction = 0; faction < 2; faction++)
		if (extraction.faction_names[faction] != NONE)
		{
			choices[faction] = control_try_and_get(object_index_from_name_index(extraction.faction_names[faction]));
			if (extraction.separate_hubs)
			{
				if (extraction.faction_profiles[faction] == NONE ||
					!extraction_authored_control(extraction.faction_names[faction], extraction.faction_hubs[faction], extraction.faction_hub_bsps[faction]))
					extraction.admitted = FALSE;
			}
			else if (!choices[faction] || choices[faction] == deploy || choices[faction] == activate || choices[faction] == loadout || choices[faction] == debrief ||
				choices[faction] == faction_calls[0] || choices[faction] == faction_calls[1] ||
				(faction && choices[1] == choices[0]) || extraction.faction_profiles[faction] == NONE ||
				control_definition_get(choices[faction]->definition_index)->control.triggers_when != 0) extraction.admitted = FALSE;
		}
	if (global_scenario->type != _scenario_type_solo)
	{
		for (faction = 0; faction < 2; faction++)
		{
			if (extraction.faction_names[faction] == NONE || extraction.faction_bipeds[faction] == NONE ||
				(ground_routes && (!extraction.separate_hubs || !extraction_ground_route_bound(faction))) ||
				((!ground_routes || extraction.dropship_names[faction] != NONE) &&
				 !extraction_regional_transport_bound(faction)))
				extraction.admitted = FALSE;
		}
	}
	/* Optional character templates share the existing faction controls/profiles. */
	for (faction = 0; faction < 2; faction++)
		if (extraction.faction_bipeds[faction] != NONE &&
			(extraction.faction_names[faction] == NONE || extraction.faction_profiles[faction] == NONE)) extraction.admitted = FALSE;
finished:
	if (extraction.admitted)
		for (squad = 0; squad < NUMBEROF(extraction.squads); squad++)
			if (extraction.squads[squad].name != NONE)
			{
				struct control_datum *choice = control_try_and_get(object_index_from_name_index(extraction.squads[squad].name));
				short ready = extraction.squads[squad].ready_group;
				short other;
				if (!choice || choice->object.name_index != extraction.squads[squad].name ||
					choice == deploy || choice == activate || choice == loadout || choice == debrief ||
					choice == choices[0] || choice == choices[1] || choice == faction_calls[0] || choice == faction_calls[1] ||
					control_definition_get(choice->definition_index)->control.triggers_when != 0)
				{ extraction.admitted = FALSE; continue; }
				for (other = 0; other < squad; other++)
					if (extraction.squads[other].name != NONE &&
						object_index_from_name_index(extraction.squads[other].name) == object_index_from_name_index(extraction.squads[squad].name))
						extraction.admitted = FALSE;
				if (ready != NONE)
				{
					struct control_datum *inputs[] = {deploy, activate, loadout, debrief, choices[0], choices[1], faction_calls[0], faction_calls[1]};
					for (other = 0; other < NUMBEROF(inputs); other++)
						if (inputs[other] && (inputs[other]->device.position_group_index == ready ||
							inputs[other]->device.power_group_index == ready)) extraction.admitted = FALSE;
					for (other = 0; other < NUMBEROF(extraction.squads); other++)
					{
						struct control_datum *input = extraction.squads[other].name != NONE ?
							control_try_and_get(object_index_from_name_index(extraction.squads[other].name)) : NULL;
						if ((other != squad && ready == extraction.squads[other].ready_group) ||
							(input && (input->device.position_group_index == ready || input->device.power_group_index == ready)))
							extraction.admitted = FALSE;
					}
				}
				for (faction = 0; faction < 2; faction++)
				{
					short outputs[3] = {extraction.dropship_boarding_groups[faction], extraction.dropship_call_groups[faction],
						extraction.dropship_landing_groups[faction]};
					for (other = 0; other < NUMBEROF(outputs); other++)
						if (outputs[other] != NONE && (ready == outputs[other] || choice->device.position_group_index == outputs[other] ||
							choice->device.power_group_index == outputs[other])) extraction.admitted = FALSE;
				}
			}
	if (extraction.admitted)
		for (faction = 0; faction < 2; faction++)
		{
			short outputs[3] = {extraction.dropship_boarding_groups[faction], extraction.dropship_call_groups[faction],
				extraction.dropship_landing_groups[faction]};
			short output;
			for (output = 0; output < NUMBEROF(outputs); output++)
			if (outputs[output] != NONE)
			{
				struct control_datum *inputs[] = {deploy, activate, loadout, debrief, choices[0], choices[1], faction_calls[0], faction_calls[1]};
				for (index = 0; index < NUMBEROF(inputs); index++)
					if (inputs[index] && (inputs[index]->device.position_group_index == outputs[output] ||
						inputs[index]->device.power_group_index == outputs[output])) extraction.admitted = FALSE;
			}
		}
	if (extraction.admitted)
		for (faction = 0; faction < 2; faction++)
		{
			if (extraction.dropship_boarding_groups[faction] != NONE)
				device_group_set_actual_value(extraction.dropship_boarding_groups[faction], 0.f);
			if (extraction.dropship_call_groups[faction] != NONE)
				device_group_set_actual_value(extraction.dropship_call_groups[faction], 0.f);
			if (extraction.dropship_landing_groups[faction] != NONE)
				device_group_set_actual_value(extraction.dropship_landing_groups[faction], 0.f);
		}
	if (extraction.admitted)
		for (squad = 0; squad < NUMBEROF(extraction.squads); squad++)
			if (extraction.squads[squad].ready_group != NONE)
				device_group_set_actual_value(extraction.squads[squad].ready_group, 0.f);
	platform_log("extraction: native hub %s; deploy %d activate %d return %d zone %d pelican %d spirit %d",
		extraction.admitted ? "admitted" : "unavailable", extraction.deploy_name,
		extraction.activate_name, extraction.return_zone, extraction.zone,
		extraction.dropship_names[0], extraction.dropship_names[1]);
	if (!extraction.admitted)
	{
		platform_log("extraction: rejected hub bindings unique %d loadout %d debrief %d starts %ld",
			unique, loadout != NULL, debrief != NULL, global_scenario->players.count);
		for (faction = 0; faction < 2; faction++)
			platform_log("extraction: faction %d choice %d profile %d body %08lx boarded %d called %d landed %d",
				faction, choices[faction] != NULL, extraction.faction_profiles[faction],
				(unsigned long)extraction.faction_bipeds[faction], extraction.dropship_boarding_groups[faction],
				extraction.dropship_call_groups[faction], extraction.dropship_landing_groups[faction]);
	}
	if (extraction.survival)
	{
		/* Reuse the native controls, volumes and settlement. Finite encounters
		 * retain their old recovery without a hub. Endless play must not
		 * reserve gear without a real escape interface. */
		extraction.evacuation = extraction.admitted;
		if (!extraction.admitted && !coop_enemies_firefight_endless())
		{
			extraction.admitted = TRUE;
			extraction.deploy_name = extraction.activate_name = extraction.loadout_name = extraction.debrief_name = NONE;
			extraction.faction_names[0] = extraction.faction_names[1] = NONE;
			extraction.faction_profiles[0] = extraction.faction_profiles[1] = NONE;
			extraction.faction_bipeds[0] = extraction.faction_bipeds[1] = NONE;
			extraction.dropship_boarding_groups[0] = extraction.dropship_boarding_groups[1] = NONE;
			extraction.dropship_call_groups[0] = extraction.dropship_call_groups[1] = NONE;
			extraction.dropship_landing_groups[0] = extraction.dropship_landing_groups[1] = NONE;
			extraction.zone = extraction.return_zone = NONE;
			extraction.dropship_activate_names[0] = extraction.dropship_activate_names[1] = NONE;
			extraction.dropship_zones[0] = extraction.dropship_zones[1] = NONE;
			extraction.dropship_return_zones[0] = extraction.dropship_return_zones[1] = NONE;
		}
		if (extraction.admitted && !extraction.suspended)
			extraction_notice(extraction.evacuation ?
				"SURVIVAL GEAR | Escape through activation/return points, or complete a finite encounter alive. Deploy at the hub to rejoin." :
				"SURVIVAL GEAR | Compatible saved gear is at risk. Complete the finite encounter alive to recover loot.");
		else if (!extraction.admitted)
			extraction_notice("SURVIVAL GEAR UNAVAILABLE | Endless recovery needs unique native hub controls and extraction/return zones. No stash reserved.");
		return;
	}
	if (extraction.admitted && !extraction.survival && regional) extraction_bind_vacant_squads();
	if (extraction.admitted && extraction.separate_hubs && global_scenario->type == _scenario_type_multiplayer)
		for (faction = 0; faction < 2; faction++)
		{
			extraction.field_use_ground[faction] = extraction_field_use_authored(extraction.ground_calls[faction]);
			extraction.field_use_air[faction] = extraction_field_use_authored(extraction.dropship_activate_names[faction]);
		}
	if (extraction.admitted) extraction_bind_supply();
	if (extraction.admitted && (ground_routes || extraction.separate_hubs)) extraction_bind_guidance();
	if (extraction.admitted && !extraction.suspended && global_scenario->type == _scenario_type_solo)
		extraction_notice("HUB | Use the deployment control to begin. No raid timer.");
	else if (!extraction.admitted)
		extraction_notice("Extraction unavailable: check native hub controls/zones, starts, dropships and optional faction controls/profiles.");
}


static boolean extraction_supply_script(char const *name)
{
	short index = hs_find_script_by_name(name);
	struct hs_script const *script;
	if (index == NONE || hs_scenario_script_disabled(index)) return FALSE;
	script = TAG_BLOCK_GET_ELEMENT(&global_scenario->hs_scripts, index, struct hs_script);
	return script->script_type == _hs_script_static && script->return_type == _hs_type_void;
}

static char const *extraction_item_name(char const *path);

static short extraction_product_count(short faction)
{
	if (!VALID_INDEX(faction, 2)) return 0;
	return extraction.pools.custom_stores ? extraction.pools.stores[faction].count : EXTRACTION_SUPPLY_PRODUCTS;
}

static struct extraction_supply_product const *extraction_products(short faction)
{
	return extraction.pools.custom_stores ? extraction_supply_orders[faction].products : extraction_supply_catalog;
}

static short extraction_delivery_bsp(short faction)
{
	return extraction.pools.custom_stores ? extraction.pools.stores[faction].bsp : extraction_supply_flights[faction].bsp;
}

static boolean extraction_bind_store(short faction, struct extraction_supply_order *order)
{
	struct extraction_store const *store = &extraction.pools.stores[faction];
	struct ai_command_list_definition const *route;
	struct scenario_trigger_volume const *zone;
	struct scenario_cutscene_flag const *cargo;
	real_point3d point = { store->position[0], store->position[1], store->position[2] };
	short i;
	if (!order->enabled || !store->count ||
		!VALID_INDEX(store->bsp, global_scenario->structure_bsp_references.count) ||
		!VALID_INDEX(store->zone, global_scenario->trigger_volumes.count) ||
		!VALID_INDEX(store->route, global_scenario->ai_command_lists.count) ||
		store->cargo != order->cargo || store->delivered != order->delivered || store->aborted != order->aborted ||
		extraction_guidance_binding(faction ? "supply_cov_in" : "supply_unsc_in") != store->approach ||
		extraction_guidance_binding(faction ? "supply_cov_release" : "supply_unsc_release") != store->release ||
		extraction_guidance_binding(faction ? "supply_cov_out" : "supply_unsc_out") != store->departure)
		return FALSE;
	route = TAG_BLOCK_GET_ELEMENT(&global_scenario->ai_command_lists, store->route, struct ai_command_list_definition);
	zone = TAG_BLOCK_GET_ELEMENT(&global_scenario->trigger_volumes, store->zone, struct scenario_trigger_volume);
	cargo = TAG_BLOCK_GET_ELEMENT(&global_scenario->cutscene_flags, store->cargo, struct scenario_cutscene_flag);
	if (strcmp(route->name, faction ? "supply_cov_delivery" : "supply_unsc_delivery") ||
		route->runtime_structure_bsp_reference_index != store->bsp ||
		!route->commands.count || route->points.count < 3 ||
		strcmp(zone->name, faction ? "supply_cov_drop_zone" : "supply_unsc_drop_zone") ||
		fabsf(point.x - cargo->position.x) > .75f || fabsf(point.y - cargo->position.y) > .75f ||
		fabsf(point.z - cargo->position.z) > .75f || !scenario_trigger_volume_test_point(store->zone, &point))
		return FALSE;
	for (i = 0; i < store->count; i++)
	{
		struct extraction_supply_product *item = &order->products[i];
		item->path = store->offers[i].path;
		item->label = extraction_item_name(item->path);
		item->price = store->offers[i].price;
		item->group = !strcmp(store->offers[i].kind, "weap") ? WEAPON_DEFINITION_TAG :
			!strcmp(store->offers[i].kind, "eqip") ? EQUIPMENT_DEFINITION_TAG : VEHICLE_DEFINITION_TAG;
		long definition = tag_loaded(item->group, item->path);
		if (definition == NONE || (unsigned long)definition != store->offers[i].id)
		{
			platform_log("extraction: faction %d supply offer %d tag mismatch: %s", faction, i, item->path);
			return FALSE;
		}
	}
	return TRUE;
}

static void extraction_bind_supply(void)
{
	short faction;
	if (!extraction.regional_receipt_valid || !scenario_uses_regional_gameplay(global_scenario)) return;
	for (faction = 0; faction < NUMBEROF(extraction_supply_orders); faction++)
	{
		struct extraction_supply_flight const *flight = &extraction_supply_flights[faction];
		struct extraction_supply_order *order = &extraction_supply_orders[faction];
		order->cargo = extraction_guidance_binding(flight->cargo);
		order->enabled = order->cargo != NONE &&
			extraction_supply_script(flight->dispatch) && extraction_supply_script(flight->cancel) &&
			hs_runtime_port_scenario_boolean(flight->busy) != NONE &&
			device_group_find_named(flight->delivered, &order->delivered) &&
			device_group_find_named(flight->aborted, &order->aborted) && order->delivered != order->aborted;
		if (extraction.pools.custom_stores)
		{
			order->enabled = extraction_bind_store(faction, order);
			if (!order->enabled && extraction_product_count(faction))
				platform_log("extraction: supply store %d disabled. Check native delivery list, pad, flags, groups and tags.", faction);
		}
	}
}

static boolean extraction_supply_released(struct extraction_supply_order const *order)
{
	return device_group_get_value(order->delivered) >= 0.5f;
}

static long extraction_supply_definition(short faction, short product)
{
	struct extraction_supply_product const *item = &extraction_products(faction)[product];
	long definition = tag_loaded(item->group, item->path);
	if (extraction.pools.custom_stores && (unsigned long)definition != extraction.pools.stores[faction].offers[product].id)
		return NONE;
	return definition;
}

static long extraction_supply_spawn(short faction, struct extraction_supply_order const *order)
{
	short bsp = extraction_delivery_bsp(faction);
	struct structure_bsp const *structure = scenario_structure_bsp_try_and_get(bsp);
	struct scenario_cutscene_flag const *flag =
		TAG_BLOCK_GET_ELEMENT(&global_scenario->cutscene_flags, order->cargo, struct scenario_cutscene_flag);
	struct object_placement_data placement;
	struct collision_bsp_test_vector_result floor;
	real_vector3d down = { 0.f, 0.f, -24.f };
	real_point3d origin = flag->position;
	long definition = extraction_supply_definition(faction, order->product);
	if (extraction.pools.custom_stores)
	{
		float const *p = extraction.pools.stores[faction].position;
		origin.x = p[0]; origin.y = p[1]; origin.z = p[2];
	}

	if (definition == NONE || !structure || !structure->collision_bsp.count) return NONE;
	origin.z += 0.1f;
	if (!collision_bsp_test_vector(FLAG(_collision_test_front_facing_surfaces_bit),
		TAG_BLOCK_GET_ELEMENT(&structure->collision_bsp, 0, struct collision_bsp),
		0, NULL, &origin, &down, 1.f, &floor)) return NONE;

	object_placement_data_new(&placement, definition, NONE);
	placement.position = origin;
	placement.position.z += down.k * floor.t + 0.35f;
	vector3d_from_angle(&placement.forward, flag->facing.yaw);
	if (extraction.pools.custom_stores)
	{
		float height = -down.k * floor.t - 0.1f;
		if (!(height >= .05f && height <= 1.6f) ||
			!scenario_trigger_volume_test_point(extraction.pools.stores[faction].zone, &placement.position)) return NONE;
	}
	return object_new_in_bsp(&placement, bsp, structure);
}

static struct extraction_run *extraction_supply_buyer(struct extraction_supply_order const *order, short faction)
{
	long slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(order->buyer);
	struct player_datum const *player = player_try_and_get(order->buyer);
	struct extraction_run *run;
	if (!VALID_INDEX(slot, NUMBEROF(extraction_runs)) || !player || player->quit_out_of_game ||
		extraction_faction((short)player->team_index) != faction) return NULL;
	run = &extraction_runs[slot];
	return run->player == order->buyer && !memcmp(order->owner, run->owner, sizeof(order->owner)) &&
		extraction_gear_owner_current(run, player) ? run : NULL;
}

static char const *extraction_supply_report(struct extraction_run *run, char const *status)
{
	run->supply_status = status;
	extraction_tell(run, status);
	return status;
}

static boolean extraction_can_afford_supply(struct extraction_run const *run, unsigned long price)
{
	return run->gear.record.credits >= price && run->gear.record.credits - price >= run->booked_fare;
}

static void extraction_update_supply(void)
{
	short faction;
	for (faction = 0; faction < NUMBEROF(extraction_supply_orders); faction++)
	{
		struct extraction_supply_flight const *flight = &extraction_supply_flights[faction];
		struct extraction_supply_order *order = &extraction_supply_orders[faction];
		struct extraction_run *run;
		unsigned long price;
		long payload;
		if (!order->active) continue;

		run = extraction_supply_buyer(order, faction);
		if (!extraction_supply_released(order))
		{
			if (device_group_get_value(order->aborted) >= 0.5f ||
				hs_runtime_port_scenario_boolean(flight->busy) == FALSE)
			{
				order->active = FALSE;
				if (run) extraction_supply_report(run, order->cancelling ?
					"Supply order cancelled. No charge." : "Supply flight aborted. No charge.");
			}
			else if (!run && !order->cancelling)
			{
				order->cancelling = TRUE;
				hs_evaluate_by_name(flight->cancel);
			}
			continue;
		}

		/* Consume the release once. Do not leave a payload in the world if
		 * placement or the existing atomic wallet update fails. */
		order->active = FALSE;
		if (!run) continue;
		price = extraction_products(faction)[order->product].price;
		payload = NONE;
		/* The buyer may have deployed while the supply aircraft was inbound. */
		if (extraction_can_afford_supply(run, price) && gear_can_spend_credits(&run->gear, price))
			payload = extraction_supply_spawn(faction, order);
		if (payload == NONE || !gear_spend_credits(&run->gear, price))
		{
			if (payload != NONE) object_delete(payload);
			extraction_supply_report(run, "Supply delivery failed. No charge.");
			continue;
		}
		extraction_supply_report(run, "Supplies delivered at your faction cargo pad.");
		if (config_string("debug.network_test")[0])
			platform_log("network test: supply delivery faction %d product %d payload %ld bsp %d credits %lu",
				faction, order->product, payload, extraction_delivery_bsp(faction), run->gear.record.credits);
	}
}

static char const *extraction_supply_action(struct extraction_run *run, short faction, boolean cancel, long product)
{
	struct extraction_supply_flight const *flight;
	struct extraction_supply_order *order;
	if (!VALID_INDEX(faction, NUMBEROF(extraction_supply_orders)) || !extraction_supply_orders[faction].enabled)
		return "Supply orders unavailable here.";
	flight = &extraction_supply_flights[faction];
	order = &extraction_supply_orders[faction];

	if (cancel)
	{
		if (!order->active || extraction_supply_buyer(order, faction) != run) return "You have no active supply order.";
		if (extraction_supply_released(order)) return "Supplies already released.";
		if (order->cancelling) return "Cancellation requested.";
		if (!hs_evaluate_by_name(flight->cancel)) return "Could not request cancellation.";
		order->cancelling = TRUE;
		run->supply_status = "Cancellation requested.";
		return run->supply_status;
	}

	if (!VALID_INDEX(product, extraction_product_count(faction))) return "Select a supply item.";
	if (order->active || hs_runtime_port_scenario_boolean(flight->busy) != FALSE) return "A faction supply flight is busy.";
	if (!extraction_can_afford_supply(run, extraction_products(faction)[product].price))
		return run->booked_fare ? "Insufficient credits after your ride reservation." : "Insufficient credits.";
	if (extraction_supply_definition(faction, (short)product) == NONE) return "This supply item is unavailable here.";
	if (!hs_evaluate_by_name(flight->dispatch) || hs_runtime_port_scenario_boolean(flight->busy) != TRUE ||
		extraction_supply_released(order) || device_group_get_value(order->aborted) >= 0.5f)
		return "Supply dispatch failed. No charge.";

	order->buyer = run->player;
	memcpy(order->owner, run->owner, sizeof(order->owner));
	order->product = (short)product;
	order->cancelling = FALSE;
	order->active = TRUE;
	return extraction_supply_report(run, "Supply aircraft inbound. Collect at your faction cargo pad.");
}

static char const *extraction_item_name(char const *path)
{
	char const *slash = strrchr(path, '\\'), *other = strrchr(path, '/');
	if (!slash || (other && other > slash)) slash = other;
	return slash ? slash + 1 : path;
}

static boolean extraction_has_debrief(short faction)
{
	return extraction.debrief_name != NONE || (VALID_INDEX(faction, 2) &&
		extraction.hub_controls[faction][_extraction_hub_debrief_control] != NONE);
}

static boolean extraction_has_regional_gear_report(short faction)
{
	return extraction.regional_receipt_valid && (extraction.loadout_name != NONE ||
		(VALID_INDEX(faction, 2) &&
		 (extraction.hub_controls[faction][_extraction_hub_loadout_control] != NONE ||
		  (extraction.separate_hubs && global_scenario->type == _scenario_type_multiplayer &&
		   extraction.faction_names[faction] != NONE))));
}

static boolean extraction_take_mission_report(struct extraction_run *run)
{
	if (run->phase != _extraction_returned || !run->report.ready || !run->report.mission ||
		run->report.presented || run->gear.pending) return FALSE;
	run->report.presented = TRUE;
	return TRUE;
}

static short extraction_report_pages(struct extraction_run const *run)
{
	return run->report.ready ? run->report.weapon_count + 2 : 1;
}

/* Report pages are read-only. The authored debrief control can additionally
 * browse and discard stash items through its existing interaction. */
static void extraction_report_lines(struct extraction_run const *run, short page,
	char lines[3][EXTRACTION_REPORT_LINE_LENGTH])
{
	struct extraction_report const *report = &run->report;
	memset(lines, 0, 3 * sizeof(lines[0]));
	if (!report->ready)
	{
		snprintf(lines[0], sizeof(lines[0]), "DEBRIEF | %s",
			run->gear.record.outcome == _gear_escaped ? "LAST RUN RECOVERED" :
			run->gear.record.outcome == _gear_lost ? "LAST RUN LOST" : "NO COMPLETED RUN");
		snprintf(lines[1], sizeof(lines[1]), "Current stash: %d/%d weapons | %d frag | %d plasma",
			(int)run->gear.record.count, GEAR_CAPACITY, (int)run->gear.record.grenades[0], (int)run->gear.record.grenades[1]);
		snprintf(lines[2], sizeof(lines[2]), "Extractions %lu | Objectives %lu | %lu cr",
			run->gear.record.extractions, run->gear.record.completed_operations, run->gear.record.credits);
	}
	else
	{
		if (report->mission)
			snprintf(lines[0], sizeof(lines[0]), "MISSION COMPLETE | %s | +%lu cr",
				run->gear.session_only ? "SESSION GEAR BANKED" : "GEAR BANKED", report->paid);
		else
			snprintf(lines[0], sizeof(lines[0]), "DEBRIEF | LAST RUN %s",
				report->outcome == _gear_escaped ? "RECOVERED" : "PERSONAL GEAR LOST");
		if (!page)
		{
			snprintf(lines[1], sizeof(lines[1]), "%s: %d weapon%s | %d frag | %d plasma",
				report->outcome == _gear_escaped ? "Secured" : "Owned loadout lost",
				(int)report->weapon_count, report->weapon_count == 1 ? "" : "s", (int)report->grenades[0], (int)report->grenades[1]);
			snprintf(lines[2], sizeof(lines[2]), "Extractions %lu | Objectives %lu | %lu cr",
				run->gear.record.extractions, run->gear.record.completed_operations, run->gear.record.credits);
		}
		else if (page <= report->weapon_count)
		{
			struct game_modes_inventory_weapon const *weapon = &report->weapons[page - 1];
			long definition = tag_loaded(WEAPON_DEFINITION_TAG, weapon->tag_path);
			snprintf(lines[1], sizeof(lines[1]), "Weapon: %.45s", extraction_item_name(weapon->tag_path));
			/* Native plasma weapons can retain a placeholder magazine. Use the
			 * same age-limited flag that native firing checks for battery depletion. */
			if (definition != NONE &&
				TEST_FLAG(weapon_definition_get(definition)->weapon.flags, _weapon_cannot_fire_at_maximum_age_bit))
				snprintf(lines[2], sizeof(lines[2]), "%s battery: %d%%",
					report->outcome == _gear_escaped ? "Recovered" : "Lost",
					(int)PIN((1.0f - weapon->age) * 100.0f, 0.0f, 100.0f));
			else
				snprintf(lines[2], sizeof(lines[2]), "%s ammo: %d/%d loaded, %d/%d spare",
					report->outcome == _gear_escaped ? "Recovered" : "Lost",
					(int)weapon->rounds_loaded[0], (int)weapon->rounds_loaded[1],
					(int)weapon->rounds_reserve[0], (int)weapon->rounds_reserve[1]);
		}
		else if (report->statistics)
		{
			snprintf(lines[1], sizeof(lines[1]), "Personal eliminations: %d | Deaths: %d", (int)report->kills, (int)report->deaths);
			snprintf(lines[2], sizeof(lines[2]), "Your equipment and combat results for this operation.");
		}
		else
		{
			snprintf(lines[1], sizeof(lines[1]), "Combat totals unavailable for this run.");
			snprintf(lines[2], sizeof(lines[2]), "No combat totals are inferred from recovered equipment.");
		}
	}
}

static void extraction_debrief(struct extraction_run *run)
{
	struct extraction_report const *report = &run->report;
	char lines[4][EXTRACTION_REPORT_LINE_LENGTH]; /* Keep the existing remote controller prefix within 62 characters. */
	short page, pages, report_pages, index;
	struct player_datum *player = player_try_and_get(run->player);
	boolean reverse = player && player->local_player_index >= 0 && player->local_player_index < MAXIMUM_NUMBER_OF_LOCAL_PLAYERS &&
		!network_chat_notice_visible();
	/* Retry only an already published save, without advancing its selection.
	 * A preview may have expired while its confirmed deletion awaited flush. */
	if (run->gear.pending) (void)gear_loadout_choice(&run->gear);
	if (run->gear.pending || run->phase == _extraction_settling || run->phase == _extraction_losing ||
		run->phase == _extraction_cancelling)
	{
		extraction_tell(run, "DEBRIEF PENDING | Settlement must finish before results.");
		return;
	}
	run->stash_preview = FALSE;
	report_pages = extraction_report_pages(run);
	pages = report_pages + run->gear.record.count;
	page = run->report_page % pages;
	memset(lines, 0, sizeof(lines));
	if (page >= report_pages)
	{
		struct gear_item const *item = &run->gear.record.items[page - report_pages];
		snprintf(lines[0], sizeof(lines[0]), "STASH %d/%d | %d/%d weapons stored",
			(int)(page - report_pages + 1), (int)run->gear.record.count, (int)run->gear.record.count, GEAR_CAPACITY);
		snprintf(lines[1], sizeof(lines[1]), "Weapon: %.45s", extraction_item_name(item->equipment.tag_path));
		snprintf(lines[2], sizeof(lines[2]), "%s", gear_item_available(&run->gear, item) ?
			"Compatible with this map and body." : "Unavailable here; safely retained in your stash.");
		snprintf(lines[3], sizeof(lines[3]), "%s", run->gear.record.phase == _gear_idle ?
			"Use: next | Crouch-use twice: confirm discard" : "Use: next | Finish this run before discarding");
		memcpy(run->discard_id, item->id, GEAR_ID_BYTES);
		run->discard_generation = run->gear.record.generation;
		run->discard_unit = player ? player->unit_index : NONE;
		run->stash_preview = TRUE;
	}
	else
	{
		extraction_report_lines(run, page, lines);
		if (report->ready) run->report.announced = TRUE;
		snprintf(lines[3], sizeof(lines[3]), "%s", report->ready ?
			"Use: next page/stash | Loadout terminal: prepare run" :
			"Use: browse stash | Loadout: prepare your next run");
	}
	run->report_page = (page + 1) % pages;
	/* The inherited HUD and chat backends have opposite record ordering. */
	for (index = 0; index < 4; index++) extraction_tell(run, lines[reverse ? 3 - index : index]);
}

static boolean extraction_loadout(struct extraction_run *run, struct game_modes_inventory *loadout,
	boolean bring_stash, short weapon_limit, short *weapons_to_reserve)
{
	struct player_datum *player;
	struct unit_datum *unit;
	short faction;
	if (!gear_loadout_limited(&run->gear, loadout, bring_stash, weapon_limit) ||
		loadout->weapon_count > weapon_limit) return FALSE;
	if (weapons_to_reserve)
		*weapons_to_reserve = run->gear.record.phase == _gear_idle ? loadout->weapon_count : 0;
	if (extraction.faction_names[0] == NONE && extraction.faction_names[1] == NONE) return TRUE;
	player = player_try_and_get(run->player);
	unit = player ? (struct unit_datum *)object_try_and_get_and_verify_type(player->unit_index, _object_mask_biped) : NULL;
	if (!unit || unit->unit.player_index != run->player) return FALSE;
	faction = extraction_faction(unit->object.owner_team_index);
	return faction != NONE && extraction.faction_names[faction] != NONE &&
		game_modes_inventory_starting_profile(extraction.faction_profiles[faction], weapon_limit,
			run->gear.grenade_room, loadout);
}

static void extraction_loadout_notice(struct extraction_run *run)
{
	struct game_modes_inventory loadout;
	char text[128];
	if (!game_modes_inventory_grenade_room(run->player, run->gear.grenade_room) || !extraction_loadout(run, &loadout, TRUE, GEAR_LOADOUT_WEAPONS, NULL))
	{
		extraction_block(run, "LOADOUT PENDING | Native equipment or stash unavailable. Retry at the terminal."); return;
	}
	run->blocked = FALSE;
	snprintf(text, sizeof(text), "LOADOUT | Stash %d/%d | %.18s / %.18s | +%d frag +%d plasma.",
		(int)run->gear.record.count, GEAR_CAPACITY,
		loadout.weapon_count > 0 ? extraction_item_name(loadout.weapons[0].tag_path) : "carried gear",
		loadout.weapon_count > 1 ? extraction_item_name(loadout.weapons[1].tag_path) : "-",
		(int)loadout.grenades[0], (int)loadout.grenades[1]);
	extraction_tell(run, text);
	extraction_tell(run, "Use: pair; Reload/Light-use: second; crouch-use: discard.");
	extraction_tell(run, "Crouch + Reload/Light + Use opens the gear bank.");
}

static struct extraction_run *extraction_overshield_run(long player_index, long unit_index)
{
	struct extraction_run *run;
	struct unit_datum const *unit;
	long slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index);
	if (player_index == NONE || !VALID_INDEX(slot, NUMBEROF(extraction_runs)) || !extraction_owns_map() ||
		extraction.suspended || cinematic_in_progress()) return NULL;
	run = &extraction_runs[slot];
	if (run->player != player_index || run->phase == _extraction_losing || run->phase == _extraction_settling ||
		run->phase == _extraction_cancelling) return NULL;
	unit = object_try_and_get_and_verify_type(unit_index, _object_mask_biped);
	if (!unit || unit->unit.player_index != player_index || unit->object.parent_object_index != NONE ||
		unit->object.maximum_shield_vitality <= 0.f || unit->object.body_vitality <= 0.f ||
		TEST_FLAG(unit->object.damage_flags, _object_dead_bit) || extraction_unit_pending_death(unit) ||
		extraction_medical_incapacitated(unit_index)) return NULL;
	if (run->overshield_body != unit_index)
	{
		run->overshield_body = unit_index;
		run->bank_full_notice[0] = run->bank_full_notice[1] = FALSE;
		run->overshields = run->camouflage = 0;
		run->overshield_active = FALSE;
	}
	return run;
}

/* Returning passengers cannot use a charge from their seat. Keep room
 * for every pickup in the same escrow that settles their weapons. */
static boolean extraction_powerup_room(struct extraction_run *run, boolean camouflage)
{
	short carried = camouflage ? run->camouflage : run->overshields;
	short banked = camouflage ? run->gear.record.camouflage : run->gear.record.overshields;
	boolean *notified = &run->bank_full_notice[camouflage ? 1 : 0];

	if (carried >= GEAR_OVERSHIELD_CARRY) return FALSE;
	if (banked + carried >= GEAR_OVERSHIELD_BANK)
	{
		if (!*notified)
			extraction_tell(run, camouflage ? "CAMO BANK FULL | Use a charge before picking up more." :
				"OVERSHIELD BANK FULL | Use a charge before picking up more.");
		*notified = TRUE;
		return FALSE;
	}
	*notified = FALSE;
	return TRUE;
}

boolean extraction_overshield_collect(long player_index)
{
	struct player_datum const *player = player_try_and_get(player_index);
	struct extraction_run *run = player ? extraction_overshield_run(player_index, player->unit_index) : NULL;
	char text[64];
	if (!run || !extraction_powerup_room(run, FALSE)) return FALSE;
	run->overshields++;
	snprintf(text, sizeof(text), "OVERSHIELD %d/3 | Press Use Equipment.", (int)run->overshields);
	extraction_tell(run, text);
	return TRUE;
}

boolean extraction_camouflage_collect(long player_index)
{
	struct player_datum const *player = player_try_and_get(player_index);
	struct extraction_run *run = player ? extraction_overshield_run(player_index, player->unit_index) : NULL;
	char text[64];

	if (!run || !extraction_powerup_room(run, TRUE)) return FALSE;
	run->camouflage++;
	snprintf(text, sizeof(text), "CAMO %d/3 | Press Use Equipment.", (int)run->camouflage);
	extraction_tell(run, text);
	return TRUE;
}

boolean extraction_camouflage_use(long player_index, boolean consume)
{
	struct player_datum const *player = player_try_and_get(player_index);
	struct extraction_run *run = player ? extraction_overshield_run(player_index, player->unit_index) : NULL;

	if (!run || !run->camouflage) return FALSE;
	if (consume) run->camouflage--;
	return TRUE;
}

boolean extraction_overshield_activate(long player_index)
{
	struct player_datum const *player = player_try_and_get(player_index);
	struct extraction_run *run = player ? extraction_overshield_run(player_index, player->unit_index) : NULL;
	struct unit_datum const *unit;
	char text[64];
	if (!run || !run->overshields) return FALSE;
	unit = unit_get(player->unit_index);
	if (TEST_FLAG(unit->object.damage_flags, _object_shield_over_charging_bit) ||
		!object_double_charge_shield(player->unit_index)) return FALSE;
	run->overshields--;
	run->overshield_active = TRUE;
	snprintf(text, sizeof(text), "OVERSHIELD ACTIVE | %d charges carried.", (int)run->overshields);
	extraction_tell(run, text);
	return TRUE;
}

boolean extraction_overshield_preserve(long unit_index)
{
	struct unit_datum const *unit;
	struct extraction_run const *run;
	long slot;
	if (!extraction_owns_map()) return FALSE;
	unit = object_try_and_get_and_verify_type(unit_index, _object_mask_biped);
	if (!unit || unit->unit.player_index == NONE) return FALSE;
	slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(unit->unit.player_index);
	if (!VALID_INDEX(slot, NUMBEROF(extraction_runs))) return FALSE;
	run = &extraction_runs[slot];
	return run->player == unit->unit.player_index && run->overshield_body == unit_index && run->overshield_active;
}

short extraction_equipment_hud_count(long player_index, long unit, boolean camouflage)
{
	long slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index);
	struct extraction_run const *run;
	if (!extraction_owns_map() || player_index == NONE || !VALID_INDEX(slot, NUMBEROF(extraction_runs))) return 0;
	run = &extraction_runs[slot];
	return run->player == player_index && run->overshield_body == unit ? (camouflage ? run->camouflage : run->overshields) : 0;
}

static short extraction_carried_powerups(struct extraction_run const *run, long unit, boolean camouflage)
{
	return extraction_owns_map() && run->overshield_body == unit ? (camouflage ? run->camouflage : run->overshields) : 0;
}

static void extraction_carried_read(struct extraction_run const *run, long unit, struct extraction_carried_view *view)
{
	struct game_modes_inventory inventory;
	short index;
	view->count = view->grenades[0] = view->grenades[1] = 0;
	view->overshields = extraction_carried_powerups(run, unit, FALSE);
	view->camouflage = extraction_carried_powerups(run, unit, TRUE);
	if (!game_modes_inventory_capture(run->player, &inventory)) return;
	view->count = inventory.weapon_count;
	memcpy(view->grenades, inventory.grenades, sizeof(view->grenades));
	for (index = 0; index < view->count; index++)
	{
		struct game_modes_inventory_weapon const *weapon = &inventory.weapons[index];
		struct extraction_terminal_item *item = &view->items[index];
		snprintf(item->name, sizeof(item->name), "%s", extraction_item_name(weapon->tag_path));
		item->definition = tag_loaded(WEAPON_DEFINITION_TAG, weapon->tag_path);
		item->object = unit_get(unit)->unit.weapon_object_indices[weapon->slot];
		item->loaded = weapon->rounds_loaded[0];
		item->spare = weapon->rounds_reserve[0];
	}
}

static char const *extraction_deposit_carried(struct extraction_run *run, long unit_index, long weapon, short grenade)
{
	struct game_modes_inventory carried, selected;
	long objects[GAME_MODES_INVENTORY_WEAPONS];
	struct unit_datum const *unit = unit_get(unit_index);
	boolean partial = weapon != NONE || grenade != NONE;
	short index, overshields = partial ? 0 : extraction_carried_powerups(run, unit_index, FALSE);
	short camouflage = partial ? 0 : extraction_carried_powerups(run, unit_index, TRUE);
	if (unit->unit.grenade_throw_state != _unit_grenade_throw_idle ||
		!game_modes_inventory_capture(run->player, &carried))
		return "Finish your current action and retry.";
	memcpy(objects, unit->unit.weapon_object_indices, sizeof(objects));
	selected = carried;
	if (partial)
	{
		selected.weapon_count = selected.grenades[0] = selected.grenades[1] = 0;
		selected.selected_slot = NONE;
		if (weapon != NONE)
		{
			for (index = 0; index < carried.weapon_count; index++)
				if (objects[carried.weapons[index].slot] == weapon) break;
			if (index == carried.weapon_count) return "Carried weapon changed. Choose it again.";
			selected.weapons[0] = carried.weapons[index];
			selected.weapon_count = 1;
		}
		else
		{
			if (!VALID_INDEX(grenade, 2) || !carried.grenades[grenade]) return "No grenades of that type to deposit.";
			selected.grenades[grenade] = 1;
		}
	}
	if (!selected.weapon_count && !selected.grenades[0] && !selected.grenades[1] && !overshields && !camouflage)
		return "You are carrying no equipment.";
	if (!gear_deposit_with_powerups(&run->gear, &selected, objects, overshields, camouflage))
		return "Bank full or unavailable. Gear kept.";
	if (!game_modes_inventory_consume_part(run->player, &carried, &selected, objects))
	{
		extraction.suspended = TRUE;
		extraction_notice("Gear bank stopped during deposit. Restart the map to reopen it.");
		return "Gear bank stopped.";
	}
	run->overshields -= overshields;
	run->camouflage -= camouflage;
	return partial ? (weapon != NONE ? "Weapon banked." : "Grenade banked.") :
		(overshields || camouflage) ? "Carried weapons, grenades and power-ups banked." : "Carried weapons and grenades banked.";
}

static boolean extraction_withdraw_gear(struct extraction_run *run, long unit_index, short item_index, short grenade_type,
	char const **message)
{
	struct gear_session *gear = &run->gear;
	struct game_modes_inventory grant;
	long created[GAME_MODES_INVENTORY_WEAPONS];
	*message = "Bank unavailable. Gear kept.";
	if (!gear_loadout(gear, &grant, FALSE)) return FALSE;
	if (VALID_INDEX(item_index, gear->record.count) && grenade_type == NONE &&
		gear_item_available(gear, &gear->record.items[item_index]))
	{
		grant.weapon_count = 1;
		grant.selected_slot = 0;
		grant.weapons[0] = gear->record.items[item_index].equipment;
		grant.weapons[0].slot = 0;
	}
	else if (item_index == NONE && VALID_INDEX(grenade_type, 2) && gear->record.grenades[grenade_type])
		grant.grenades[grenade_type] = 1;
	else
	{
		*message = "No compatible equipment here.";
		return FALSE;
	}
	if (!game_modes_inventory_add(run->player, &grant, created))
	{
		*message = "No usable carry slot. Gear kept.";
		return FALSE;
	}
	if (!gear_withdraw(gear, item_index, grenade_type, created[0]))
	{
		game_modes_inventory_revoke(unit_index, &grant, created);
		return FALSE;
	}
	*message = "Withdrawn. Deposit again to save it.";
	return TRUE;
}

static boolean extraction_deploy(struct extraction_run *run, struct player_datum *player, boolean bring_stash, short weapon_limit);

/* Internal Deploy and Squad bindings on separate-hub multiplayer maps
 * can opt out of direct player targeting through the native device flag. */
static boolean extraction_hub_binding_ready(short faction, long control)
{
	if (extraction.separate_hubs && global_scenario->type == _scenario_type_multiplayer &&
		VALID_INDEX(faction, 2) && extraction.faction_names[faction] != NONE)
		return device_can_change_position_via_binding(control);
	return device_can_change_position(control);
}

static char const *extraction_terminal_deploy(struct extraction_run *run, long unit, boolean bring_stash, short weapon_limit)
{
	struct player_datum *player = player_try_and_get(run->player);
	struct control_datum const *control;
	short faction, name;
	long control_index;
	if (!player || player->unit_index != unit || !extraction_at_hub(unit)) return "Return to base to deploy.";
	faction = extraction_faction((short)player->team_index);
	if (extraction.separate_hubs)
	{
		if (!VALID_INDEX(faction, 2) || !extraction_in_faction_hub(faction, unit) ||
			extraction_faction(unit_get(unit)->object.owner_team_index) != faction)
			return "Use your own faction's base.";
		name = extraction.hub_controls[faction][_extraction_hub_deploy_control];
	}
	else name = extraction.deploy_name;
	if (name == NONE) return "This base has no deploy control.";
	control_index = object_index_from_name_index(name);
	control = control_try_and_get(control_index);
	if (!control || control->object.name_index != name ||
		control_definition_get(control->definition_index)->control.triggers_when != 0 ||
		!extraction_hub_binding_ready(faction, control_index) ||
		(scenario_uses_regional_gameplay(global_scenario) &&
		 object_get_regional_bsp(control_index) != object_get_regional_bsp(unit)))
		return "Deploy is unavailable at this base.";
	if (weapon_limit != GEAR_LOADOUT_WEAPONS)
	{
		struct game_modes_inventory carried;
		if (!game_modes_inventory_capture(run->player, &carried) || carried.weapon_count)
			return "Deposit your carried weapons before issuing this loadout.";
	}
	if (!extraction_deploy(run, player, bring_stash, weapon_limit))
	{
		/* Unlike a physical switch, the terminal requires an idle bank
		 * before every request. A published but unconfirmed reservation
		 * cannot be retried here. Refund it through the normal host tick. */
		if (run->gear.record.phase == _gear_reserved)
		{
			run->phase = _extraction_cancelling;
			run->retry_tick = game_time_get();
		}
		if (run->phase == _extraction_cancelling)
			return "Deployment cancelled. Recovery pending. Wait for the loadout return.";
		return "Deployment did not start. Check gear and squad.";
	}
	/* Every loadout choice uses the authored deployment switch effect. */
	control_apply_touch_effect(control_index);
	return "Deployment started.";
}

static void extraction_squad_choose(struct extraction_run *run, struct player_datum const *player,
	short squad, boolean in_hub);

/* The selector is still the authored squad binding. Its location scopes the
 * choice to this faction without requiring a second interaction. */
static boolean extraction_hub_squad_available(short faction, short squad)
{
	short bsp, zone, name;
	long object;
	struct control_datum const *control;

	if (!extraction.separate_hubs || !VALID_INDEX(faction, 2) ||
		!VALID_INDEX(squad, NUMBEROF(extraction.squads))) return FALSE;
	bsp = extraction.faction_hub_bsps[faction];
	zone = extraction.faction_hubs[faction];
	name = extraction.squads[squad].name;
	if (bsp == NONE || zone == NONE || name == NONE) return FALSE;
	object = object_index_from_name_index(name);
	control = control_try_and_get(object);
	return control && control->object.name_index == name && object_get_regional_bsp(object) == bsp &&
		scenario_trigger_volume_test_point(zone, &control->object.position) && extraction_hub_binding_ready(faction, object);
}

/* Bank only real native reserves. Battery placeholders, loaded rounds,
 * issued equipment and incompatible definitions never create loose ammo. */
static boolean extraction_ammo_limits(struct gear_item const *item, short limits[2])
{
	if (!item->recovered || !game_modes_inventory_weapon_compatible(&item->equipment)) return FALSE;
	long tag = tag_loaded(WEAPON_DEFINITION_TAG, item->equipment.tag_path);
	if (tag == NONE) return FALSE;
	struct weapon_definition const *definition = weapon_definition_get(tag);
	limits[0] = limits[1] = 0;
	for (short i = 0; i < definition->weapon.magazines.count; ++i)
	{
		struct weapon_magazine_definition const *m = TAG_BLOCK_GET_ELEMENT(
			&definition->weapon.magazines, i, struct weapon_magazine_definition);
		limits[i] = MAX(m->rounds_total_initial, m->rounds_total_maximum);
	}
	return limits[0] > 0 || limits[1] > 0;
}

static char const *extraction_apply_gear_action(struct extraction_run *run, long unit, unsigned long generation,
	enum extraction_terminal_action action, long index, short grenade_type)
{
	char const *message;
	if (!gear_ready_at_hub(&run->gear)) return "Terminal unavailable. Gear kept.";
	if (run->gear.record.generation != generation) return "Stash changed. Review the updated list.";
	if (action == _extraction_terminal_squad)
	{
		struct player_datum const *player = player_try_and_get(run->player);
		short faction = player ? extraction_faction((short)player->team_index) : NONE;
		short previous = run->squad;

		if (!player || player->unit_index != unit || !VALID_INDEX(faction, 2) ||
			!VALID_INDEX(index, NUMBEROF(extraction.squads)) || !extraction_in_faction_hub(faction, unit) ||
			extraction_faction(unit_get(unit)->object.owner_team_index) != faction ||
			!extraction_hub_squad_available(faction, (short)index))
			return "Squad unavailable at this base.";
		extraction_squad_choose(run, player, (short)index, TRUE);
		if (run->squad == previous) return "Squad unchanged. Check the operation status.";
		return run->squad == NONE ? "Squad left." : "Squad joined.";
	}
	if (action == _extraction_terminal_supply_buy || action == _extraction_terminal_supply_cancel)
	{
		struct player_datum const *player = player_try_and_get(run->player);
		return extraction_supply_action(run, player ? extraction_faction((short)player->team_index) : NONE,
			action == _extraction_terminal_supply_cancel, index);
	}
	if (action == _extraction_terminal_deploy || action == _extraction_terminal_deploy_starter ||
		action == _extraction_terminal_deploy_unarmed || action == _extraction_terminal_deploy_one)
		return extraction_terminal_deploy(run, unit,
			action == _extraction_terminal_deploy || action == _extraction_terminal_deploy_one,
			action == _extraction_terminal_deploy_unarmed ? 0 :
			action == _extraction_terminal_deploy_one ? 1 : GEAR_LOADOUT_WEAPONS);
	if (action == _extraction_terminal_deploy_reserve_one || action == _extraction_terminal_deploy_reserve_two)
		return extraction_terminal_deploy(run, unit, TRUE, action == _extraction_terminal_deploy_reserve_one ? 3 : 4);
	if (action == _extraction_terminal_deposit) return extraction_deposit_carried(run, unit, NONE, NONE);
	if (action == _extraction_terminal_deposit_selected && ((index != NONE) != (grenade_type != NONE)))
		return extraction_deposit_carried(run, unit, index, grenade_type);
	if (action == _extraction_terminal_deposit_powerup || action == _extraction_terminal_withdraw_powerup)
	{
		boolean deposit = action == _extraction_terminal_deposit_powerup;
		boolean camouflage = grenade_type == 3;
		short *charges = camouflage ? &run->camouflage : &run->overshields;
		if ((grenade_type != 2 && !camouflage) || extraction_overshield_run(run->player, unit) != run)
			return "Power-up storage unavailable.";
		if (deposit ? !*charges : *charges >= GEAR_OVERSHIELD_CARRY)
			return deposit ? "None of this power-up carried." : "Power-up carry limit reached.";
		if (!gear_transfer_powerup(&run->gear, camouflage, deposit ? 1 : -1))
			return deposit ? "Power-up bank full or unavailable." : "None available to withdraw.";
		*charges += deposit ? -1 : 1;
		return deposit ? "Power-up banked." : "Power-up withdrawn. Press Use Equipment.";
	}
	if (action == _extraction_terminal_withdraw)
	{
		if (index != NONE && !VALID_INDEX(index, run->gear.record.count)) return "Select a banked weapon.";
		extraction_withdraw_gear(run, unit, (short)index, grenade_type, &message);
		return message;
	}
	if (!VALID_INDEX(index, run->gear.record.count)) return "Select a banked weapon.";
	if (action == _extraction_terminal_bank_ammo || action == _extraction_terminal_refill_ammo)
	{
		short limits[2];
		boolean deposit = action == _extraction_terminal_bank_ammo;
		if (!extraction_ammo_limits(&run->gear.record.items[index], limits))
			return "Choose a recovered weapon with reserve ammo capacity.";
		if (!gear_transfer_ammo(&run->gear, (short)index, generation, limits, deposit))
			return deposit ? "No spare rounds moved. Check bank space." : "No rounds moved. Check ammo and reserve space.";
		return deposit ? "Spare rounds banked. Loaded rounds kept." : "Reserve refilled from banked rounds.";
	}
	if (action == _extraction_terminal_sell)
		return gear_sell_weapon(&run->gear, run->gear.record.items[index].id, generation) ?
			"Sold for 25 credits." : "Sale unavailable. Weapon kept.";
	if (action == _extraction_terminal_primary || action == _extraction_terminal_secondary ||
		action == _extraction_terminal_reserve_first || action == _extraction_terminal_reserve_second)
	{
		short slot = action == _extraction_terminal_primary ? 0 :
			action == _extraction_terminal_secondary ? 1 : action == _extraction_terminal_reserve_first ? 2 : 3;
		return gear_select_weapon(&run->gear, index, slot) ?
			"Loadout saved for your next deployment." : "That loadout slot is unavailable.";
	}
	return "Select a terminal action.";
}

static void extraction_hud_bank(struct extraction_run *run, long unit, long control, boolean back, boolean choose, boolean store)
{
	static struct
	{
		enum extraction_terminal_action action;
		char const *name;
	} const actions[] =
	{
		{ _extraction_terminal_withdraw, "Withdraw" },
		{ _extraction_terminal_primary, "Set primary" },
		{ _extraction_terminal_secondary, "Set secondary" },
		{ _extraction_terminal_sell, "Sell" },
		{ _extraction_terminal_reserve_first, "Set first reserve" },
		{ _extraction_terminal_reserve_second, "Set second reserve" },
		{ _extraction_terminal_bank_ammo, "Bank spare ammo" },
		{ _extraction_terminal_refill_ammo, "Refill reserve" }
	};
	struct gear_record const *record = &run->gear.record;
	char const *feedback = NULL;
	char title[80], text[64];
	struct player_datum const *player = player_try_and_get(run->player);
	short faction = player ? extraction_faction((short)player->team_index) : NONE;
	short index, type, consumables = extraction_owns_map() ? 4 : 2;
	short squads[EXTRACTION_SQUADS], squad_count = 0;
	short first_supply = _extraction_bank_first_weapon + record->count + consumables;
	boolean supplies = VALID_INDEX(faction, NUMBEROF(extraction_supply_orders)) && extraction_supply_orders[faction].enabled;
	short first_squad = first_supply + (supplies ? extraction_product_count(faction) + 1 : 0);
	long now = game_time_get();

	for (index = 0; index < EXTRACTION_SQUADS; index++)
		if (extraction_hub_squad_available(faction, index)) squads[squad_count++] = index;
	if (run->hud_bank.row >= first_squad + squad_count)
		run->hud_bank.row = _extraction_bank_summary;

	if (unit_get(unit)->object.parent_object_index != NONE)
	{
		run->hud_bank.page = _extraction_bank_closed;
		extraction_tell(run, "Leave the vehicle to use the gear terminal.");
		return;
	}
	if (!gear_ready_at_hub(&run->gear))
	{
		extraction_tell(run, "Gear bank is waiting for a save. Retry Use.");
		return;
	}
	if (run->hud_bank.page == _extraction_bank_closed || run->hud_bank.unit != unit ||
		run->hud_bank.control != control || run->hud_bank.generation != record->generation)
	{
		if (run->hud_bank.page != _extraction_bank_closed) feedback = "Review the current stash before confirming.";
		run->hud_bank.page = _extraction_bank_items;
		run->hud_bank.unit = unit;
		run->hud_bank.control = control;
		run->hud_bank.row = store && supplies ? first_supply : 0;
		if (!store && extraction_take_mission_report(run))
		{
			run->hud_bank.page = _extraction_bank_report;
			run->hud_bank.report_page = 0;
		}
	}
	else if (back)
	{
		if (run->hud_bank.page == _extraction_bank_confirm) run->hud_bank.page = _extraction_bank_actions;
		else if (run->hud_bank.page == _extraction_bank_actions || run->hud_bank.page == _extraction_bank_report ||
			run->hud_bank.page == _extraction_bank_carried || run->hud_bank.page == _extraction_bank_order)
			run->hud_bank.page = _extraction_bank_items;
		else
		{
			run->hud_bank.page = _extraction_bank_closed;
			extraction_tell(run, "Gear terminal closed. Use opens it again.");
			return;
		}
	}
	else if (run->hud_bank.page == _extraction_bank_carried)
	{
		if (choose)
			feedback = extraction_apply_gear_action(run, unit, run->hud_bank.generation,
				run->hud_bank.deposit_grenade >= 2 ? _extraction_terminal_deposit_powerup : _extraction_terminal_deposit_selected,
				run->hud_bank.deposit_weapon, run->hud_bank.deposit_grenade);
		else
			run->hud_bank.deposit_row++;
	}
	else if (run->hud_bank.page == _extraction_bank_report)
		run->hud_bank.report_page = (run->hud_bank.report_page + 1) % extraction_report_pages(run);
	else if (run->hud_bank.page == _extraction_bank_order)
	{
		if (!choose || now > run->hud_bank.confirm_until)
		{
			feedback = "Order not placed.";
			run->hud_bank.page = _extraction_bank_items;
		}
		else if (now >= run->hud_bank.confirm_after)
		{
			feedback = extraction_apply_gear_action(run, unit, run->hud_bank.generation,
				_extraction_terminal_supply_buy, run->hud_bank.row - first_supply, NONE);
			run->hud_bank.page = _extraction_bank_items;
		}
	}
	else if (run->hud_bank.page == _extraction_bank_confirm)
	{
		if (!choose || now > run->hud_bank.confirm_until)
		{
			run->hud_bank.page = _extraction_bank_actions;
			feedback = "Sale cancelled. Weapon kept.";
		}
		else if (now >= run->hud_bank.confirm_after)
		{
			feedback = extraction_apply_gear_action(run, unit, run->hud_bank.generation,
				_extraction_terminal_sell, run->hud_bank.row - _extraction_bank_first_weapon, NONE);
			run->hud_bank.page = _extraction_bank_items;
			run->hud_bank.row = 0;
		}
	}
	else if (run->hud_bank.page == _extraction_bank_actions)
	{
		if (!choose) run->hud_bank.action = (run->hud_bank.action + 1) % NUMBEROF(actions);
		else if (actions[run->hud_bank.action].action == _extraction_terminal_sell)
		{
			if (record->items[run->hud_bank.row - _extraction_bank_first_weapon].recovered)
			{
				run->hud_bank.page = _extraction_bank_confirm;
				run->hud_bank.confirm_after = now + TICKS_PER_SECOND;
				run->hud_bank.confirm_until = now + 10 * TICKS_PER_SECOND;
			}
			else feedback = "Only recovered weapons can be sold.";
		}
		else
		{
			feedback = extraction_apply_gear_action(run, unit, run->hud_bank.generation,
				actions[run->hud_bank.action].action, run->hud_bank.row - _extraction_bank_first_weapon, NONE);
			run->hud_bank.page = _extraction_bank_items;
			run->hud_bank.row = 0;
		}
	}
	else if (!choose)
	{
		short row = run->hud_bank.row + 1;
		/* Show squad choices before the variable-length stash and store. */
		if (squad_count && row == _extraction_bank_first_weapon) row = first_squad;
		else if (squad_count && row == first_squad + squad_count) row = _extraction_bank_first_weapon;
		else if (row == first_squad) row = _extraction_bank_summary;
		run->hud_bank.row = row;
	}
	else if (run->hud_bank.row >= first_squad)
		feedback = extraction_apply_gear_action(run, unit, run->hud_bank.generation, _extraction_terminal_squad,
			squads[run->hud_bank.row - first_squad], NONE);
	else if (supplies && run->hud_bank.row >= first_supply)
	{
		if (run->hud_bank.row == first_supply + extraction_product_count(faction))
			feedback = extraction_apply_gear_action(run, unit, run->hud_bank.generation, _extraction_terminal_supply_cancel, NONE, NONE);
		else
		{
			run->hud_bank.page = _extraction_bank_order;
			run->hud_bank.confirm_after = now + TICKS_PER_SECOND;
			run->hud_bank.confirm_until = now + 10 * TICKS_PER_SECOND;
		}
	}
	else if (run->hud_bank.row == _extraction_bank_summary)
	{
		run->hud_bank.page = _extraction_bank_report;
		run->hud_bank.report_page = 0;
	}
	else if (run->hud_bank.row == _extraction_bank_deposit)
	{
		feedback = extraction_apply_gear_action(run, unit, run->hud_bank.generation, _extraction_terminal_deposit, NONE, NONE);
		run->hud_bank.row = 0;
	}
	else if (run->hud_bank.row == _extraction_bank_select_deposit)
	{
		run->hud_bank.page = _extraction_bank_carried;
		run->hud_bank.deposit_row = 0;
	}
	else if (run->hud_bank.row == _extraction_bank_deploy || run->hud_bank.row == _extraction_bank_keep_stash ||
		run->hud_bank.row == _extraction_bank_unarmed || run->hud_bank.row == _extraction_bank_one ||
		run->hud_bank.row == _extraction_bank_reserve_one || run->hud_bank.row == _extraction_bank_reserve_two)
	{
		feedback = extraction_apply_gear_action(run, unit, run->hud_bank.generation,
			run->hud_bank.row == _extraction_bank_deploy ? _extraction_terminal_deploy :
			run->hud_bank.row == _extraction_bank_unarmed ? _extraction_terminal_deploy_unarmed :
			run->hud_bank.row == _extraction_bank_one ? _extraction_terminal_deploy_one :
			run->hud_bank.row == _extraction_bank_reserve_one ? _extraction_terminal_deploy_reserve_one :
			run->hud_bank.row == _extraction_bank_reserve_two ? _extraction_terminal_deploy_reserve_two : _extraction_terminal_deploy_starter,
			NONE, NONE);
		if (run->phase == _extraction_deployed) return;
	}
	else if (run->hud_bank.row >= _extraction_bank_first_weapon + record->count)
	{
		short consumable = run->hud_bank.row - _extraction_bank_first_weapon - record->count;
		feedback = extraction_apply_gear_action(run, unit, run->hud_bank.generation,
			consumable >= 2 ? _extraction_terminal_withdraw_powerup : _extraction_terminal_withdraw, NONE, consumable);
		run->hud_bank.row = 0;
	}
	else if (run->hud_bank.row >= _extraction_bank_first_weapon)
	{
		run->hud_bank.page = _extraction_bank_actions;
		run->hud_bank.action = 0;
	}

	run->hud_bank.generation = record->generation;
	if (run->hud_bank.page == _extraction_bank_carried)
	{
		struct extraction_carried_view carried;
		short row;
		extraction_carried_read(run, unit, &carried);
		row = run->hud_bank.deposit_row % (carried.count + consumables);
		run->hud_bank.deposit_row = row;
		run->hud_bank.deposit_weapon = row < carried.count ? carried.items[row].object : NONE;
		run->hud_bank.deposit_grenade = row < carried.count ? NONE : row - carried.count;
		if (run->hud_bank.deposit_weapon != NONE)
			snprintf(title, sizeof(title), "Deposit %.32s | %d/%d ammo", carried.items[row].name,
				carried.items[row].loaded, carried.items[row].spare);
		else if (run->hud_bank.deposit_grenade >= 2)
			snprintf(title, sizeof(title), "Deposit %s | %d carried",
				run->hud_bank.deposit_grenade == 2 ? "overshield" : "camo",
				run->hud_bank.deposit_grenade == 2 ? carried.overshields : carried.camouflage);
		else
			snprintf(title, sizeof(title), "Deposit %s grenade | %d carried", run->hud_bank.deposit_grenade ? "plasma" : "frag",
				carried.grenades[run->hud_bank.deposit_grenade]);
		extraction_tell(run, "Use: next | Reload/Light + Use: deposit one");
		extraction_tell(run, feedback ? feedback : "Crouch + Use: back");
		extraction_tell(run, title);
		return;
	}
	if (run->hud_bank.page == _extraction_bank_report)
	{
		char lines[3][EXTRACTION_REPORT_LINE_LENGTH];
		extraction_report_lines(run, run->hud_bank.report_page, lines);
		extraction_tell(run, "Use: next report page | Crouch + Use: back");
		extraction_tell(run, lines[2]);
		extraction_tell(run, lines[1]);
		extraction_tell(run, lines[0]);
		return;
	}
	index = run->hud_bank.row - _extraction_bank_first_weapon;
	type = index - record->count;
	if (run->hud_bank.row >= first_squad)
	{
		short squad = squads[run->hud_bank.row - first_squad];
		if (extraction.squads[squad].title[0])
			snprintf(title, sizeof(title), "%s %s | Squad %02d", run->squad == squad ? "Leave" : "Accept",
				extraction.squads[squad].title, squad + 1);
		else snprintf(title, sizeof(title), "%s Squad %02d%s", run->squad == squad ? "Leave" :
			extraction.squads[squad].ready_group != NONE ? "Accept" : "Join", squad + 1,
			extraction.squads[squad].ready_group != NONE ? " mission" : "");
		extraction_tell(run, "Use: next | Reload/Light + Use: select");
		if (feedback) extraction_tell(run, feedback);
		else if (extraction.squads[squad].briefing[0]) extraction_tell(run, extraction.squads[squad].briefing);
	}
	else if (supplies && run->hud_bank.row >= first_supply)
	{
		short product = run->hud_bank.row - first_supply;
		if (VALID_INDEX(product, extraction_product_count(faction)))
		{
			struct extraction_supply_product const *item = &extraction_products(faction)[product];
			snprintf(title, sizeof(title), "Order %.30s | %lu credits (%lu available)", item->label, item->price, record->credits);
		}
		else snprintf(title, sizeof(title), "Cancel supply order");
		if (run->hud_bank.page == _extraction_bank_order)
			extraction_tell(run, "Wait 1s, then repeat Reload/Light + Use to order.");
		else
			extraction_tell(run, "Use: next | Reload/Light + Use: select");
		extraction_tell(run, feedback ? feedback : "Crouch + Use: back");
	}
	else if (run->hud_bank.page == _extraction_bank_confirm)
	{
		snprintf(title, sizeof(title), "Sell %.28s for 25 credits?", extraction_item_name(record->items[index].equipment.tag_path));
		extraction_tell(run, "Wait 1s, then repeat Reload/Light + Use to sell.");
		extraction_tell(run, "Use or Crouch + Use cancels.");
	}
	else
	{
		if (run->hud_bank.page == _extraction_bank_actions)
			snprintf(title, sizeof(title), "%s | %.30s", actions[run->hud_bank.action].name, extraction_item_name(record->items[index].equipment.tag_path));
		else if (VALID_INDEX(index, record->count))
		{
			struct gear_item const *item = &record->items[index];
			snprintf(title, sizeof(title), "%.24s | %d/%d ammo | %ld banked", extraction_item_name(item->equipment.tag_path),
				(int)item->equipment.rounds_loaded[0], (int)item->equipment.rounds_reserve[0], gear_ammo_balance(record, index));
		}
		else if (type >= 2 && type < consumables)
			snprintf(title, sizeof(title), "Withdraw %s | %d banked", type == 2 ? "overshield" : "camo",
				type == 2 ? record->overshields : record->camouflage);
		else if (VALID_INDEX(type, 2) && index >= 0)
			snprintf(title, sizeof(title), "Withdraw %s grenade | %d banked", type ? "plasma" : "frag", record->grenades[type]);
		else if (run->hud_bank.row == _extraction_bank_deploy || run->hud_bank.row == _extraction_bank_keep_stash)
			snprintf(title, sizeof(title), "%s", run->hud_bank.row == _extraction_bank_deploy ?
				"Deploy with selected gear" : "Deploy and keep the stash banked");
		else if (run->hud_bank.row == _extraction_bank_unarmed)
			snprintf(title, sizeof(title), "Deploy unarmed");
		else if (run->hud_bank.row == _extraction_bank_one)
			snprintf(title, sizeof(title), "Deploy with one weapon");
		else if (run->hud_bank.row == _extraction_bank_reserve_one || run->hud_bank.row == _extraction_bank_reserve_two)
			snprintf(title, sizeof(title), "Deploy with two weapons plus %d reserve",
				run->hud_bank.row == _extraction_bank_reserve_one ? 1 : 2);
		else if (run->hud_bank.row == _extraction_bank_deposit)
			snprintf(title, sizeof(title), "Deposit all carried equipment");
		else if (run->hud_bank.row == _extraction_bank_select_deposit)
			snprintf(title, sizeof(title), "Choose equipment to deposit");
		else
			snprintf(title, sizeof(title), "GEAR BANK | %d weapons | %lu credits", (int)record->count, record->credits);
		extraction_tell(run, run->hud_bank.row == _extraction_bank_summary ?
			"Use: next | Reload/Light + Use: report" : "Use: next | Reload/Light + Use: select");
		if (feedback) extraction_tell(run, feedback);
		else if (!run->hud_bank.row)
		{
			snprintf(text, sizeof(text), "%d frag | %d plasma | Crouch + Use: close", record->grenades[0], record->grenades[1]);
			extraction_tell(run, text);
		}
		else extraction_tell(run, "Crouch + Use: back");
	}
	extraction_tell(run, title);
}

static void extraction_manage_gear(struct extraction_run *run, long unit_index, boolean crouch, boolean modifier)
{
	struct gear_session *gear = &run->gear;
	struct unit_datum const *unit = unit_get(unit_index);
	short count, item_index, grenade_type;
	char text[96];

	if (unit->object.parent_object_index != NONE)
	{
		extraction_tell(run, "GEAR BANK | Leave the vehicle to manage equipment.");
		return;
	}
	if (!gear_ready_at_hub(gear))
	{
		extraction_tell(run, "GEAR BANK | Waiting for the previous save. Retry Use.");
		return;
	}
	count = gear->record.count;
	if (run->gear_page && run->gear_page_generation != gear->record.generation)
	{
		run->gear_page = 0;
		run->gear_sale_at = 0;
		extraction_tell(run, "GEAR BANK | Inventory changed. Use again to browse.");
		return;
	}
	if (crouch && modifier && run->gear_page > 0 && run->gear_page <= count)
	{
		struct gear_item const *item = &gear->record.items[run->gear_page - 1];
		long now = game_time_get();
		if (!item->recovered)
		{
			extraction_tell(run, "TRADE | Only equipment recovered in Extraction can be sold.");
			return;
		}
		if (run->gear_sale_at && now - run->gear_sale_at <= 10 * TICKS_PER_SECOND &&
			!memcmp(run->gear_sale_id, item->id, GEAR_ID_BYTES))
		{
			if (now - run->gear_sale_at < TICKS_PER_SECOND) return;
			if (!gear_sell_weapon(gear, run->gear_sale_id, run->gear_page_generation))
			{
				extraction_tell(run, "SALE BLOCKED | Weapon kept. Check your balance or retry.");
				return;
			}
			run->gear_sale_at = 0;
			run->gear_page = 0;
			snprintf(text, sizeof(text), "SOLD | %d credits. Balance %lu.",
				GEAR_WEAPON_SALE_CREDITS, gear->record.credits);
			run->gear_page_generation = gear->record.generation;
			extraction_tell(run, text);
			return;
		}
		else
		{
			run->gear_sale_at = now ? now : 1;
			memcpy(run->gear_sale_id, item->id, GEAR_ID_BYTES);
			snprintf(text, sizeof(text), "SELL %.25s FOR %d CREDITS?", extraction_item_name(item->equipment.tag_path),
				GEAR_WEAPON_SALE_CREDITS);
			extraction_tell(run, text);
			extraction_tell(run, "Wait 1s, then repeat Crouch + Reload/Light + Use.");
			extraction_tell(run, "Use alone cancels the sale.");
			return;
		}
	}
	else if (crouch && modifier)
	{
		run->gear_sale_at = 0;
		run->gear_browser = !run->gear_browser;
		run->gear_page = 0;
		if (!run->gear_browser)
		{
			extraction_loadout_notice(run);
			return;
		}
	}
	else
	{
		boolean cancelling = run->gear_sale_at != 0;
		run->gear_sale_at = 0;
		if (cancelling)
		{
			extraction_tell(run, "SALE CANCELLED | Weapon remains banked.");
			return;
		}
		if (!crouch && !modifier) run->gear_page = (run->gear_page + 1) % (count + 3);
	}

	run->gear_page = MIN(run->gear_page, count + 2);
	item_index = run->gear_page > 0 && run->gear_page <= count ? run->gear_page - 1 : NONE;
	grenade_type = run->gear_page > count ? run->gear_page - count - 1 : NONE;

	if (crouch && !modifier && !run->gear_page)
	{
		extraction_tell(run, extraction_deposit_carried(run, unit_index, NONE, NONE));
		if (extraction.suspended) return;
	}
	else if (crouch && !modifier && item_index != NONE)
	{
		if (gear_select_weapon(gear, item_index, 0))
		{
			extraction_tell(run, "SELECTED | Weapon moved to the first loadout slot.");
			run->gear_page = 0;
		}
		else
		{
			extraction_tell(run, "LOADOUT | Weapon unavailable here or save pending.");
			if (gear->pending) run->gear_page = 0;
		}
	}
	else if (!crouch && modifier && run->gear_page)
	{
		char const *message;
		if (extraction_withdraw_gear(run, unit_index, item_index, grenade_type, &message) && item_index != NONE)
			run->gear_page = 0;
		extraction_tell(run, message);
	}

	run->gear_page_generation = gear->record.generation;
	if (!run->gear_page)
	{
		struct game_modes_inventory loadout;
		extraction_tell(run, "Use: browse | Crouch + Use: deposit");
		if (game_modes_inventory_grenade_room(run->player, gear->grenade_room) &&
			extraction_loadout(run, &loadout, TRUE, GEAR_LOADOUT_WEAPONS, NULL))
		{
			snprintf(text, sizeof(text), "NEXT RUN | %.18s / %.18s",
				loadout.weapon_count ? extraction_item_name(loadout.weapons[0].tag_path) : "carried gear",
				loadout.weapon_count > 1 ? extraction_item_name(loadout.weapons[1].tag_path) : "-");
			extraction_tell(run, text);
		}
		snprintf(text, sizeof(text), "BANK | %d/%d arms | %d frag | %d plasma | %lu cr",
			(int)gear->record.count, GEAR_CAPACITY, (int)gear->record.grenades[0], (int)gear->record.grenades[1],
			gear->record.credits);
		extraction_tell(run, text);
	}
	else if (item_index != NONE)
	{
		struct gear_item const *item = &gear->record.items[item_index];
		if (gear_item_available(gear, item))
		{
			extraction_tell(run, "Use: next | Crouch + Use: select first loadout slot");
			extraction_tell(run, item->recovered ? "Reload/Light+Use: take | Add Crouch: sell" :
				"Reload/Light + Use: withdraw to hands");
		}
		else
		{
			extraction_tell(run, "Use: next | Unavailable here. Stored safely.");
			if (item->recovered) extraction_tell(run, "Crouch + Reload/Light + Use to sell.");
		}
		snprintf(text, sizeof(text), "%d/%d | %.22s | Ammo %d/%d",
			(int)item_index + 1, (int)count, extraction_item_name(item->equipment.tag_path),
			(int)item->equipment.rounds_loaded[0], (int)item->equipment.rounds_reserve[0]);
		extraction_tell(run, text);
	}
	else
	{
		snprintf(text, sizeof(text), "GEAR BANK | %d %s grenades",
			(int)gear->record.grenades[grenade_type], grenade_type ? "plasma" : "frag");
		extraction_tell(run, text);
		extraction_tell(run, "Use: next | Reload/Light + Use: withdraw one");
	}
}

static boolean extraction_squad_busy(short squad, struct extraction_run const *except)
{
	short index;
	if (!VALID_INDEX(squad, NUMBEROF(extraction.squads))) return FALSE;
	for (index = 0; index < NUMBEROF(extraction_runs); index++)
	{
		struct extraction_run const *member = &extraction_runs[index];
		if (member == except || member->squad != squad || !member->squad_operation ||
			member->squad_operation != extraction.squads[squad].operation) continue;
		/* A departed slot still belongs to this operation until the update
		 * closes its gear and records the outcome. */
		if (member->phase == _extraction_returned ? member->gear.pending :
			(member->phase != _extraction_hub && member->phase != _extraction_lost))
			return TRUE;
	}
	return FALSE;
}

static void extraction_squad_notice(short squad, char const *text)
{
	short index;
	for (index = 0; index < NUMBEROF(extraction_runs); index++)
		if (extraction_runs[index].squad == squad) extraction_tell(&extraction_runs[index], text);
}

static struct extraction_squad_choice *extraction_squad_choice(byte const owner[GEAR_ID_BYTES])
{
	short index;
	for (index = 0; index < NUMBEROF(extraction.squad_choices); index++)
		if (extraction.squad_choices[index].remembered &&
			!memcmp(extraction.squad_choices[index].owner, owner, GEAR_ID_BYTES))
			return &extraction.squad_choices[index];
	return NULL;
}

static boolean extraction_remember_squads(void)
{
#ifdef HALO_GAME_BROWSER
	return game_connection() == _game_connection_network_server && delta_peer_game_on_delta();
#else
	return FALSE;
#endif
}

static boolean extraction_squad_choice_in_use(struct extraction_squad_choice const *choice)
{
	short slot, squad = choice->squad;
	/* A later operation supersedes this callback. A banked operation
	 * already has its result, even if another member is still settling. */
	if (choice->escrow_operation && VALID_INDEX(squad, NUMBEROF(extraction.squads)) &&
		choice->escrow_operation == extraction.squads[squad].operation && !extraction.squads[squad].banked)
		return TRUE;
	for (slot = 0; slot < NUMBEROF(extraction_runs); slot++)
	{
		struct extraction_run const *member = &extraction_runs[slot];
		if (member->squad == squad && member->gear.opened &&
			!memcmp(member->owner, choice->owner, GEAR_ID_BYTES))
			return TRUE;
	}
	return FALSE;
}

static void extraction_remember_squad(struct extraction_run const *run, short faction)
{
	struct extraction_squad_choice *choice;
	short index;
	if (!extraction_remember_squads()) return;
	choice = extraction_squad_choice(run->owner);
	if (run->squad == NONE)
	{
		if (choice) choice->remembered = FALSE;
		return;
	}
	if (!choice)
	{
		for (index = 0; index < NUMBEROF(extraction.squad_choices); index++)
			if (!extraction.squad_choices[index].remembered) break;
		if (index == NUMBEROF(extraction.squad_choices))
		{
			short scanned;
			for (scanned = 0; scanned < NUMBEROF(extraction.squad_choices); scanned++)
			{
				index = extraction.next_squad_choice;
				extraction.next_squad_choice = (short)((index + 1) % NUMBEROF(extraction.squad_choices));
				if (!extraction_squad_choice_in_use(&extraction.squad_choices[index])) break;
			}
			if (scanned == NUMBEROF(extraction.squad_choices)) return;
		}
		choice = &extraction.squad_choices[index];
		memset(choice, 0, sizeof(*choice));
	}
	memcpy(choice->owner, run->owner, GEAR_ID_BYTES);
	choice->squad = run->squad;
	choice->faction = faction;
	choice->remembered = TRUE;
}

static boolean extraction_squad_admit(struct extraction_run const *run, short squad, short faction, short *count)
{
	short index, members = 0;
	for (index = 0; index < NUMBEROF(extraction_runs); index++)
	{
		struct extraction_run const *member = &extraction_runs[index];
		struct player_datum *other;
		if (member == run || member->squad != squad) continue;
		other = player_try_and_get(member->player);
		if (!other || other->quit_out_of_game) continue;
		if (extraction_faction((short)other->team_index) != faction)
		{
			extraction_tell(run, "SQUAD FACTION MISMATCH | Join members of your faction or choose another squad."); return FALSE;
		}
		members++;
	}
	if (members >= EXTRACTION_SQUAD_MEMBERS)
	{
		extraction_tell(run, "SQUAD FULL | Six members maximum. Choose another squad."); return FALSE;
	}
	*count = members;
	return TRUE;
}

static boolean extraction_restore_squad(struct extraction_run *run, struct player_datum const *player)
{
	struct extraction_squad_choice const *choice;
	struct unit_datum const *unit;
	short members;
	if (run->squad != NONE || !extraction_remember_squads()) return TRUE;
	choice = extraction_squad_choice(run->owner);
	if (!choice) return TRUE;
	unit = (struct unit_datum const *)object_try_and_get_and_verify_type(player->unit_index, _object_mask_biped);
	if (!unit || extraction_faction((short)player->team_index) != choice->faction ||
		extraction_faction(unit->object.owner_team_index) != choice->faction)
	{
		extraction_tell(run, "SQUAD FACTION MISMATCH | Select your previous faction or choose another squad."); return FALSE;
	}
	if (extraction_squad_busy(choice->squad, run))
	{
		extraction_tell(run, "SQUAD IN FIELD | Wait for your squad to return or choose another squad."); return FALSE;
	}
	if (!extraction_squad_admit(run, choice->squad, choice->faction, &members)) return FALSE;
	run->squad = choice->squad;
	run->squad_operation = 0;
	extraction_tell(run, "SQUAD REJOINED | Your selection has been restored.");
	return TRUE;
}

static void extraction_squad_choose(struct extraction_run *run, struct player_datum const *player,
	short squad, boolean in_hub)
{
	short members;
	short faction = extraction_faction((short)player->team_index);
	char text[128];
	if (!in_hub || unit_get(player->unit_index)->object.parent_object_index != NONE ||
		(run->phase != _extraction_hub && run->phase != _extraction_lost && run->phase != _extraction_returned) ||
		extraction_squad_busy(run->squad, run) ||
		(squad != run->squad && extraction_squad_busy(squad, run)))
	{
		extraction_tell(run, "SQUAD LOCKED | Choose on foot at the hub before the squad deploys, or after its operation ends."); return;
	}
	if (!extraction_open_gear(run, player)) return;
	if (run->squad == squad)
	{
		run->squad = NONE; run->squad_operation = 0;
		extraction_remember_squad(run, faction);
		extraction_tell(run, "SQUAD LEFT | TEAM radio: faction. Gear stays yours. Choose a squad before deployment."); return;
	}
	if (faction == NONE || extraction_faction(unit_get(player->unit_index)->object.owner_team_index) != faction)
	{
		extraction_tell(run, "SQUAD UNAVAILABLE | Select a compatible native faction first."); return;
	}
	if (!extraction_squad_admit(run, squad, faction, &members)) return;
	run->squad = squad; run->squad_operation = 0;
	extraction_remember_squad(run, faction);
	platform_log("extraction: player %ld joined squad %d", DATUM_INDEX_TO_ABSOLUTE_INDEX(run->player), squad + 1);
	snprintf(text, sizeof(text), "SQUAD %02d | %d/6 members. TEAM radio: squad. Gear stays individually owned. Use again at hub to leave.",
		squad + 1, members + 1);
	extraction_squad_notice(squad, text);
}

/* A regional hub with one available squad does not need a separate
 * selection step. Keep authored selectors for hubs with a real choice. */
static short extraction_hub_default_squad(short faction)
{
	short squad, result = NONE;
	for (squad = 0; squad < NUMBEROF(extraction.squads); squad++)
	{
		if (!extraction_hub_squad_available(faction, squad)) continue;
		if (result != NONE) return NONE;
		result = squad;
	}
	return result;
}

static boolean extraction_squad_deployment_ready(struct extraction_run *run,
	struct player_datum const *player)
{
	short squad = run->squad;
	if (squad == NONE && extraction.separate_hubs)
	{
		short faction = extraction_faction((short)player->team_index);
		struct unit_datum const *unit = unit_get(player->unit_index);
		short candidate = extraction_hub_default_squad(faction);
		if (candidate != NONE && extraction_faction(unit->object.owner_team_index) == faction &&
			unit->object.parent_object_index == NONE && extraction_in_faction_hub(faction, player->unit_index))
		{
			short members;
			if (extraction_squad_busy(candidate, run))
			{
				extraction_tell(run, "SQUAD IN FIELD | Wait at the base until your squad returns.");
				return FALSE;
			}
			if (!extraction_squad_admit(run, candidate, faction, &members)) return FALSE;
			run->squad = squad = candidate;
			run->squad_operation = 0;
			extraction_remember_squad(run, faction);
		}
	}
	if (VALID_INDEX(squad, NUMBEROF(extraction.squads)) && extraction.squads[squad].name != NONE)
	{
		boolean busy = extraction_squad_busy(squad, run);

		if (busy && run->squad_operation == extraction.squads[squad].operation)
		{
			extraction_tell(run, "SQUAD IN FIELD | Wait for your current operation to finish before redeploying."); return FALSE;
		}
		/* A reconnect can finish the previous slot's escrow during this
		 * use action, before the host update reports that operation. */
		if (!busy && extraction.squads[squad].operation && !extraction.squads[squad].notified)
		{
			extraction_tell(run, "SQUAD REPORT PENDING | Retry deployment after the current operation settles."); return FALSE;
		}
		return TRUE;
	}
	for (squad = 0; squad < NUMBEROF(extraction.squads); squad++)
		if (extraction.squads[squad].name != NONE)
		{
			extraction_tell(run, "CHOOSE SQUAD | Use a Squad Selector at your base, then use Deploy."); return FALSE;
		}
	return TRUE; /* Older maps retain their existing ungrouped operation. */
}

static boolean extraction_squad_objectives_ready(struct extraction_run const *run)
{
	short group;
	if (!VALID_INDEX(run->squad, NUMBEROF(extraction.squads))) return TRUE;
	group = extraction.squads[run->squad].ready_group;
	return group == NONE || (run->squad_operation && run->squad_operation == extraction.squads[run->squad].operation &&
		device_group_get_value(group) == 1.f);
}

static void extraction_set_player_team(struct player_datum *player, struct unit_datum *unit, short team)
{
	if (unit->unit.actor_index != NONE) actor_set_team(unit->unit.actor_index, team);
	unit->object.owner_team_index = team;
	player->team_index = team;
	ai_update_team_status();
}

static boolean extraction_wake_mission_script(char const *name, boolean reusable)
{
	short index;
	for (index = 0; index < MIN(global_scenario->hs_scripts.count, SHORT_MAX); index++)
	{
		struct hs_script const *script = TAG_BLOCK_GET_ELEMENT(&global_scenario->hs_scripts, index, struct hs_script);
		if (!strcmp(script->name, name) && script->return_type == _hs_type_void &&
			(script->script_type == _hs_script_dormant || (reusable && script->script_type == _hs_script_continuous)))
			return hs_wake_by_name(name);
	}
	return FALSE;
}

static struct player_starting_location const *extraction_pool_deployment(
	struct extraction_run const *run, short faction, short *region, short *bsp)
{
	struct extraction_pool_map const *pool = extraction_regional_pool_map();
	short candidates[EXTRACTION_POOL_REGIONS_MAXIMUM];
	short count, index;

	if (!pool || !VALID_INDEX(faction, 2))
		return NULL;
	if (VALID_INDEX(run->squad, NUMBEROF(extraction.squads)) && extraction_squad_busy(run->squad, run))
	{
		short pinned = extraction.squads[run->squad].pool_region;
		if (!VALID_INDEX(pinned, pool->region_count))
			return NULL;
		candidates[0] = pinned;
		count = 1;
	}
	else
	{
		count = pool->region_count;
		for (index = 0; index < count; index++)
			candidates[index] = index;
	}
	/* Trying each region at most once keeps rejected starts from giving the
	 * next region in receipt order a disproportionate chance of selection. */
	while (count > 0)
	{
		short draw = count == 1 ? 0 : random_range(0, count);
		short candidate = candidates[draw];
		short candidate_bsp = pool->regions[candidate].bsp_index;
		short choice;
		candidates[draw] = candidates[--count];
		for (choice = 0; choice < 2; choice++)
		{
			short row = game_engine_extraction_pool_start(candidate, choice);
			struct player_starting_location const *start;
			if (!VALID_INDEX(row, global_scenario->players.count))
				continue;
			start = TAG_BLOCK_GET_ELEMENT(&global_scenario->players, row, struct player_starting_location);
			if (start->team_index != NONE && start->team_index != (faction == 0 ? _team_red : _team_blue))
				continue;
			if (!players_extraction_deployment_clear(run->player, start, candidate_bsp))
			{
				platform_log("extraction: deployment row %d bsp %d is unavailable", row, candidate_bsp);
				continue;
			}
			*region = candidate;
			*bsp = candidate_bsp;
			return start;
		}
	}
	return NULL;
}

static boolean extraction_pool_world_busy(struct extraction_run const *deploying)
{
	short index;
	for (index = 0; index < NUMBEROF(extraction_runs); index++)
	{
		struct extraction_run const *run = &extraction_runs[index];
		if (run != deploying && (run->phase == _extraction_deployed || run->phase == _extraction_activating ||
			run->phase == _extraction_ready || run->phase == _extraction_settling || run->phase == _extraction_losing ||
			(run->phase == _extraction_returned && run->gear.pending)))
			return TRUE;
	}
	return FALSE;
}

static boolean extraction_deploy(struct extraction_run *run, struct player_datum *player, boolean bring_stash, short weapon_limit)
{
	struct game_modes_inventory loadout;
	long created[GAME_MODES_INVENTORY_WEAPONS];
	short weapons_to_reserve, faction = extraction_faction((short)player->team_index);
	boolean managed_transport = VALID_INDEX(faction, 2) && extraction.dropship_boarding_groups[faction] != NONE;
	short starting_squad = NONE, pool_region = NONE, deployment_bsp = NONE, origin_bsp = NONE;
	struct player_starting_location const *start = NULL;
	real_point3d origin;
	real_vector3d origin_forward, origin_up, forward;
	if (extraction_medical_incapacitated(player->unit_index)) return FALSE;
	run->discard_deadline = 0;
	if (!extraction_open_gear(run, player) || !extraction_restore_squad(run, player) ||
		!extraction_squad_deployment_ready(run, player)) return FALSE;
	weapons_to_reserve = 0;
	if (!game_modes_inventory_grenade_room(run->player, run->gear.grenade_room) ||
		!(!weapon_limit ? run->gear.record.phase == _gear_idle && gear_loadout(&run->gear, &loadout, FALSE) :
			extraction_loadout(run, &loadout, bring_stash, weapon_limit, &weapons_to_reserve)) ||
		!game_modes_inventory_loadout_valid(&loadout))
	{
		extraction_block(run, "DEPLOYMENT PENDING | Select compatible gear and retry; no recovered equipment granted."); return FALSE;
	}
	if (weapon_limit == 1 && loadout.weapon_count != 1)
	{
		extraction_tell(run, "DEPLOYMENT BLOCKED | No compatible banked or faction starter weapon.");
		return FALSE;
	}
	if (weapon_limit > GEAR_LOADOUT_WEAPONS &&
		(run->gear.record.phase == _gear_reserved ? run->gear.record.reserved_count : weapons_to_reserve) != weapon_limit)
	{
		extraction_tell(run, "DEPLOYMENT BLOCKED | Bank enough compatible weapons for the selected reserves.");
		return FALSE;
	}
	/* Neither a managed flight nor Survival's automatic result screen
	 * can rely on players dropping surplus equipment before settlement. */
	if (managed_transport || extraction.survival)
	{
		short type;
		int shortfall = run->gear.record.count - weapons_to_reserve + GAME_MODES_INVENTORY_WEAPONS - GEAR_CAPACITY;
		if (shortfall > 0)
		{
			char notice[128];
			snprintf(notice, sizeof(notice), "STASH FULL | Free %d stash slot%s at loadout or bring compatible stored gear.",
				shortfall, shortfall == 1 ? "" : "s");
			if (extraction.survival)
				extraction_block(run, "STASH FULL | Survival banking paused. Free weapon slots at HQ before playing.");
			else extraction_tell(run, notice);
			return FALSE;
		}
		/* The native grant adds grenades to what the player already has.
		 * Only the amount actually reserved frees bank space for the return. */
		for (type = 0; type < NUMBEROF(run->gear.grenade_room); ++type)
		{
			int banked = run->gear.record.grenades[type];
			int room = run->gear.grenade_room[type];
			int reserved = bring_stash && run->gear.record.phase == _gear_idle ? MIN(room, banked) : 0;
			int maximum = unit_get(player->unit_index)->unit.grenade_counts[type] + room;
			if (banked - reserved > SHORT_MAX - maximum)
			{
				if (extraction.survival)
					extraction_block(run, "GRENADE BANK FULL | Survival banking paused. Make room at HQ before playing.");
				else extraction_tell(run, type ? "PLASMA BANK FULL | Use carried plasma grenades and deploy with banked gear." :
					"FRAG BANK FULL | Use carried frag grenades and deploy with banked gear.");
				return FALSE;
			}
		}
	}
	/* Physical insertion starts at the hub even when regional loot pools are enabled. */
	if (game_engine_extraction_pools_enabled() && (!managed_transport || extraction.survival))
	{
		start = extraction_pool_deployment(run, faction, &pool_region, &deployment_bsp);
		if (!start)
		{
			extraction_block(run, "DEPLOYMENT BLOCKED | No compatible squad start is clear. Retry when a start is free.");
			return FALSE;
		}
	}
	if (!gear_reserve_limited(&run->gear, bring_stash, weapon_limit))
	{
		extraction_block(run, "DEPLOYMENT PENDING | Select compatible gear and retry; no recovered equipment granted."); return FALSE;
	}
	if (!game_modes_inventory_apply(run->player, &loadout, created))
	{
		if (!gear_cancel_reservation(&run->gear)) run->phase = _extraction_cancelling;
		run->retry_tick = game_time_get();
		extraction_block(run, "DEPLOYMENT BLOCKED | Native loadout could not be placed; reserved gear is returning to the stash."); return FALSE;
	}
	if (start)
	{
		struct object_datum const *body = object_get(player->unit_index);
		origin_bsp = object_get_regional_bsp(player->unit_index);
		if (origin_bsp == NONE) origin_bsp = global_structure_bsp_index_get();
		origin = body->object.position;
		origin_forward = body->object.forward;
		origin_up = body->object.up;
		vector3d_from_angle(&forward, start->facing);
		if (!players_extraction_deployment_move(run->player, deployment_bsp, &start->position, &forward, global_up3d))
		{
			game_modes_inventory_revoke(player->unit_index, &loadout, created);
			if (!gear_cancel_reservation(&run->gear)) run->phase = _extraction_cancelling;
			run->retry_tick = game_time_get();
			extraction_block(run, "DEPLOYMENT BLOCKED | The regional start is unavailable. Gear returned.");
			return FALSE;
		}
	}
	if (!gear_confirm_deployment(&run->gear))
	{
		if (start && !players_extraction_deployment_move(run->player, origin_bsp, &origin, &origin_forward, &origin_up))
		{
			run->restore_pose = TRUE;
			run->restore_unit = player->unit_index;
			run->restore_bsp = origin_bsp;
			run->restore_position = origin;
			run->restore_forward = origin_forward;
			run->restore_up = origin_up;
			run->phase = _extraction_cancelling;
		}
		/* No tick/input occurs between grant and confirmation. Remove only
		 * this grant before refunding; never leave usable unissued equipment. */
		game_modes_inventory_revoke(player->unit_index, &loadout, created);
		if (!gear_cancel_reservation(&run->gear)) run->phase = _extraction_cancelling;
		run->retry_tick = game_time_get();
		extraction_block(run, run->restore_pose ? "DEPLOYMENT CANCELLED | Restoring your original position and loadout." :
			"DEPLOYMENT PENDING | Stash confirmation failed. Retry after storage recovers.");
		return FALSE;
	}
	gear_track_reserved(&run->gear, created);
	if (start)
	{
		players_extraction_deployment_commit(run->player, &forward);
		platform_log("extraction: player %ld deployed to pool %d bsp %d",
			(long)DATUM_INDEX_TO_ABSOLUTE_INDEX(run->player), pool_region, deployment_bsp);
	}
	/* Native campaign Player and Human are distinct teams. On a map with
	 * faction selection, the default UNSC run uses the same team as the
	 * UNSC terminal once the loadout has been durably issued. */
	if (global_scenario->type == _scenario_type_solo && !extraction.survival &&
		extraction.faction_names[0] != NONE && player->team_index == _game_team_player)
	{
		struct unit_datum *unit = unit_get(player->unit_index);
		if (unit->object.owner_team_index == _game_team_player)
			extraction_set_player_team(player, unit, _game_team_human);
	}
	/* All concurrent deployments use the same physical map. Refresh the world
	 * only on a committed deployment after every previous raid is settled. */
	if (game_engine_extraction_pools_enabled() && !extraction_pool_world_busy(run))
		game_engine_begin_extraction_pool_run();
	if (VALID_INDEX(run->squad, NUMBEROF(extraction.squads)))
	{
		if (!extraction_squad_busy(run->squad, run))
		{
			starting_squad = run->squad;
			strcpy(extraction.squads[starting_squad].task, extraction.squads[starting_squad].briefing);
			extraction.squads[run->squad].pool_region = pool_region;
			if (!++extraction.squads[run->squad].operation) ++extraction.squads[run->squad].operation;
			extraction.squads[run->squad].notified = FALSE;
			extraction.squads[run->squad].banked = FALSE;
			extraction.squads[run->squad].unconfirmed_escape = FALSE;
			if (extraction.squads[run->squad].ready_group != NONE)
				device_group_set_actual_value(extraction.squads[run->squad].ready_group, 0.f);
		}
		run->squad_operation = extraction.squads[run->squad].operation;
	}
	run->start_kills = player->statistics.kills[0]; run->start_deaths = player->statistics.deaths;
	run->statistics_started = TRUE; run->npc_kills = 0; run->report_page = 0;
	run->objectives_announced = FALSE;
	run->unit = player->unit_index; run->local_player = player->local_player_index;
	run->dropship = NONE;
	run->booked_fare = 0;
	run->ride_boarded = FALSE;
	run->field_reached = FALSE;
	run->field_exit_ready = FALSE;
	run->field_exit_stable_ticks = 0;
	run->field_exit_notice_pending = run->field_exit_notice_sent = FALSE;
	run->ground_evacuation = FALSE;
	run->resupply_visited = FALSE;
	memset(run->guidance_route_next, 0, sizeof(run->guidance_route_next));
	run->phase = _extraction_deployed; run->activation_ticks = 0; run->blocked = FALSE; run->loadout_seen = FALSE;
	run->gear_browser = FALSE; run->gear_sale_at = 0;
	run->hud_bank.page = _extraction_bank_closed;
	run->field_hud.open = FALSE;
	run->retry_tick = game_time_get();
	if (!extraction.survival && starting_squad != NONE)
	{
		char script[32];

		/* The new roster and cleared objective gate are visible to the
		 * authored setup. Later members keep this operation's state. */
		snprintf(script, sizeof(script), "forerunner_squad_%02d_begin", starting_squad + 1);
		if (extraction_wake_mission_script(script, TRUE))
			platform_log("extraction: squad %d operation %lu began; authored setup woken",
				starting_squad + 1, extraction.squads[starting_squad].operation);
	}
	if (managed_transport && !extraction.survival && extraction.pools.fares[faction])
		extraction_tell(run, "DEPLOYED | At HQ, hold Reload or Light + Action with no target. Book a ride in Transport or leave by ground.");
	else if (VALID_INDEX(faction, 2) && extraction.ground_calls[faction] != NONE &&
		(!managed_transport || extraction.survival))
		extraction_tell(run, "DEPLOYED | Proceed on foot or by vehicle. Use your field evacuation terminal, then return to base to bank.");
	else if (!extraction.survival && VALID_INDEX(faction, 2) && extraction.dropship_names[faction] != NONE)
		extraction_tell(run, faction == 0 ?
			"DEPLOYED | Board a Pelican passenger seat." :
			"DEPLOYED | Board a Spirit passenger seat.");
	else if (!weapon_limit) extraction_tell(run, "DEPLOYED UNARMED | Stored gear stays banked.");
	else extraction_tell(run, !extraction.survival && !run->gear.record.reserved_count && !run->gear.record.reserved_grenades[0] && !run->gear.record.reserved_grenades[1] ?
		"DEPLOYED | Stored gear stays safe. Native starters/carried gear and field loot must escape to be recovered. No raid timer." : extraction.survival ?
		"SURVIVAL DEPLOYED | Gear is at risk. Recover through an available evacuation point or finite victory." :
		"DEPLOYED | Gear is at risk until escape, including disconnects. No raid timer.");
	return TRUE;
}

static void extraction_discard_choice(struct extraction_run *run, long unit_index, boolean stash)
{
	struct gear_item const *choice;
	long now = game_time_get();
	char text[128];
	boolean confirming = run->discard_deadline && now <= run->discard_deadline && run->discard_unit == unit_index &&
		run->discard_stash == stash;
	/* An already published deletion remains the exact same transaction even
	 * after the preview timer. It must not become another item selection. */
	if (run->discard_deadline && run->gear.pending && run->gear.record.generation == run->discard_generation + 1)
		confirming = TRUE;

	if (unit_get(unit_index)->object.parent_object_index != NONE)
	{
		run->discard_deadline = 0;
		extraction_tell(run, "DISCARD BLOCKED | Leave the vehicle before managing stored gear.");
		return;
	}
	if (confirming && now < run->discard_after) return;
	/* Preserve a pending deletion's exact identity even though that item has
	 * already left the published record. Another choice must not be removed. */
	if (confirming && (run->gear.record.generation == run->discard_generation ||
		run->gear.record.generation == run->discard_generation + 1))
	{
		if (!gear_discard(&run->gear, run->discard_id, run->discard_generation))
		{
			if (!run->gear.pending && run->gear.record.generation != run->discard_generation)
			{
				run->discard_deadline = 0;
				extraction_tell(run, "DISCARD CANCELLED | Stash changed. Use again to review the current weapon.");
				return;
			}
			extraction_block(run, "DISCARD PENDING | Saved gear unchanged or awaiting confirmation. Retry crouch-use; no other item will be removed.");
			return;
		}
		run->discard_deadline = 0; run->blocked = FALSE; run->stash_preview = FALSE;
		extraction_tell(run, "DISCARD COMPLETE | One confirmed stored weapon removed. Other gear and grenades are safe.");
		return;
	}
	choice = NULL;
	if (stash)
	{
		short index;
		if (!run->stash_preview || run->discard_unit != unit_index ||
			run->discard_generation != run->gear.record.generation || run->gear.record.phase != _gear_idle)
		{
			run->discard_deadline = 0; run->stash_preview = FALSE;
			extraction_tell(run, "STASH PREVIEW EXPIRED | Finish your run, then use the report terminal to review a stored item.");
			return;
		}
		for (index = 0; index < run->gear.record.count; index++)
			if (!memcmp(run->discard_id, run->gear.record.items[index].id, GEAR_ID_BYTES))
				choice = &run->gear.record.items[index];
	}
	else choice = gear_loadout_choice(&run->gear);
	if (!choice)
	{
		if (run->gear.pending)
		{
			extraction_block(run, "STASH PENDING | Wait for the existing save to finish; no new discard was submitted.");
			return;
		}
		run->discard_deadline = 0;
		extraction_tell(run, "NO STORED WEAPON | No compatible saved weapon is available to discard.");
		return;
	}
	memcpy(run->discard_id, choice->id, GEAR_ID_BYTES);
	run->discard_stash = stash;
	run->discard_generation = run->gear.record.generation; run->discard_unit = unit_index;
	run->discard_after = now + TICKS_PER_SECOND; run->discard_deadline = now + 10 * TICKS_PER_SECOND;
	snprintf(text, sizeof(text), "DISCARD %.20s (%d/%d ammo)? Wait 1s; release/use again while crouched within 10s. Stand-use cancels.",
		extraction_item_name(choice->equipment.tag_path), (int)choice->equipment.rounds_loaded[0], (int)choice->equipment.rounds_reserve[0]);
	extraction_tell(run, text);
}

static boolean extraction_call_owner_current(struct extraction_run const *run, struct player_datum const *player)
{
	return !player->quit_out_of_game && player->unit_index == run->unit &&
		player->local_player_index == run->local_player && !run->gear.pending &&
		run->gear.record.phase == _gear_deployed && extraction_gear_owner_current(run, player);
}

/* A waiting player can trade the air call for a fresh ground hold. Do
 * not redirect a boarded passenger or alter another squad member's call. */
static boolean extraction_can_activate(struct extraction_run const *run, boolean ground)
{
	return run->phase == _extraction_deployed ||
		(ground && !extraction.survival && run->phase == _extraction_ready &&
		 !run->ground_evacuation && run->dropship == NONE);
}

static boolean extraction_begin_activation(struct extraction_run *run, struct player_datum const *player, boolean ground)
{
	if (!extraction_can_activate(run, ground) || !extraction_call_owner_current(run, player)) return FALSE;

	run->booked_fare = 0;
	run->ride_boarded = FALSE;
	run->field_reached = TRUE;
	run->ground_evacuation = ground;
	run->phase = _extraction_activating;
	run->activation_ticks = 10 * TICKS_PER_SECOND;
	extraction_tell(run, "EXTRACTION ACTIVATED | Hold this zone for ten seconds. Leaving cancels activation.");
	return TRUE;
}

static void extraction_begin_squad_activation(struct extraction_run const *caller, short faction)
{
	short index, squad = caller->squad;

	if (extraction.survival || !VALID_INDEX(faction, NUMBEROF(extraction.dropship_names)) ||
		extraction.dropship_names[faction] == NONE || extraction.dropship_boarding_groups[faction] == NONE ||
		!VALID_INDEX(squad, NUMBEROF(extraction.squads)) || extraction.squads[squad].name == NONE ||
		!caller->squad_operation || caller->squad_operation != extraction.squads[squad].operation) return;

	for (index = 0; index < NUMBEROF(extraction_runs); index++)
	{
		struct extraction_run *member = &extraction_runs[index];
		struct player_datum const *player;
		struct unit_datum const *unit;

		if (member->phase != _extraction_deployed || member->squad != squad ||
			member->squad_operation != caller->squad_operation) continue;
		player = player_try_and_get(member->player);
		if (!player || extraction_faction((short)player->team_index) != faction) continue;
		unit = (struct unit_datum const *)object_try_and_get_and_verify_type(member->unit, _object_mask_biped);
		if (!unit || unit->unit.player_index != member->player || unit->object.parent_object_index != NONE ||
			extraction_faction(unit->object.owner_team_index) != faction ||
			TEST_FLAG(unit->object.damage_flags, _object_dead_bit) || extraction_unit_pending_death(unit) ||
			extraction_medical_incapacitated(member->unit) ||
			!extraction_at_call_zone(faction, member->unit)) continue;
		extraction_begin_activation(member, player, FALSE);
	}
}

static short extraction_store_faction(short name)
{
	struct scenario_object_name const *binding;
	short faction;
	if (!global_scenario || !VALID_INDEX(name, global_scenario->object_names.count)) return NONE;
	binding = TAG_BLOCK_GET_ELEMENT(&global_scenario->object_names, name, struct scenario_object_name);
	if (binding->runtime_object_type != _object_type_control) return NONE;
	for (faction = 0; faction < NUMBEROF(extraction_store_names); faction++)
		if (!strcmp(binding->name, extraction_store_names[faction])) return faction;
	return NONE;
}

static short extraction_hub_control(short name, short *faction)
{
	short side, service;

	if (name == NONE) return NONE;
	if (extraction.separate_hubs && extraction.regional_receipt_valid)
	{
		side = extraction_store_faction(name);
		if (side != NONE)
		{
			*faction = side;
			return _extraction_hub_loadout_control;
		}
	}
	for (side = 0; side < 2; side++)
	{
		for (service = 0; service < NUMBER_OF_EXTRACTION_HUB_CONTROLS; service++)
			if (name == extraction.hub_controls[side][service])
			{
				*faction = side;
				return service;
			}
		/* The lobby assigns factions in multiplayer. The faction control is the
		 * main terminal even on caches that also have legacy service controls. */
		if (extraction.separate_hubs && global_scenario->type == _scenario_type_multiplayer &&
			name == extraction.faction_names[side])
		{
			*faction = side;
			return _extraction_hub_loadout_control;
		}
	}
	return NONE;
}

static wchar_t const *extraction_control_label(short name, short *squad)
{
	short index, faction, service;

	if (name == NONE || (!extraction_owns_map() &&
		!(extraction.survival && extraction.admitted && extraction.evacuation && extraction_requested()))) return NULL;

	service = extraction_hub_control(name, &faction);
	if (name == extraction.deploy_name || service == _extraction_hub_deploy_control)
		return extraction_hub_prompts[_extraction_hub_deploy_control];
	if (name == extraction.activate_name || name == extraction.dropship_activate_names[0] ||
		name == extraction.dropship_activate_names[1]) return extraction_air_call_prompt;
	if (name == extraction.ground_calls[0] || name == extraction.ground_calls[1])
		return extraction_ground_call_prompt;
	if (name == extraction.loadout_name || service == _extraction_hub_loadout_control)
		return extraction.regional_receipt_valid && extraction_store_faction(name) != NONE ?
			extraction_store_prompt : extraction_hub_prompts[_extraction_hub_loadout_control];
	if (name == extraction.debrief_name || service == _extraction_hub_debrief_control)
		return extraction_hub_prompts[_extraction_hub_debrief_control];
	if (name == extraction.faction_names[0])
		return global_scenario->type == _scenario_type_multiplayer ?
			extraction_faction_briefing_prompts[0] : L"Press %action to choose UNSC";
	if (name == extraction.faction_names[1])
		return global_scenario->type == _scenario_type_multiplayer ?
			extraction_faction_briefing_prompts[1] : L"Press %action to choose Covenant";
	for (index = 0; index < NUMBEROF(extraction.squads); index++)
	{
		if (name == extraction.squads[index].name)
		{
			*squad = index;
			return extraction_squad_prompt;
		}
	}
	return NULL;
}

static wchar_t const *extraction_regional_control_prompt(short name_index)
{
	struct scenario_object_name const *binding;
	short faction, service, squad;

	if (!VALID_INDEX(name_index, global_scenario->object_names.count)) return NULL;
	binding = TAG_BLOCK_GET_ELEMENT(&global_scenario->object_names, name_index, struct scenario_object_name);
	if (binding->runtime_object_type != _object_type_control) return NULL;
	if (extraction_store_faction(name_index) != NONE) return extraction_store_prompt;
	if (!strcmp(binding->name, "extraction_loadout"))
		return extraction_hub_prompts[_extraction_hub_loadout_control];
	if (!strcmp(binding->name, "extraction_deploy"))
		return extraction_hub_prompts[_extraction_hub_deploy_control];
	if (!strcmp(binding->name, "extraction_debrief"))
		return extraction_hub_prompts[_extraction_hub_debrief_control];
	if (!strcmp(binding->name, "extraction_activate") ||
		!strcmp(binding->name, "extraction_pelican_activate") ||
		!strcmp(binding->name, "extraction_spirit_activate"))
		return extraction_air_call_prompt;
	for (faction = 0; faction < 2; faction++)
	{
		for (service = 0; service < NUMBER_OF_EXTRACTION_HUB_CONTROLS; service++)
			if (!strcmp(binding->name, extraction_hub_control_names[faction][service]))
				return extraction_hub_prompts[service];
		if (!strcmp(binding->name, extraction_ground_call_names[faction]))
			return extraction_ground_call_prompt;
		if (!strcmp(binding->name, faction ? "extraction_covenant" : "extraction_unsc"))
			return extraction_hub_prompts[_extraction_hub_loadout_control];
	}
	for (squad = 0; squad < NUMBEROF(extraction.squads); squad++)
	{
		char name[32];
		snprintf(name, sizeof(name), "extraction_squad_%02d", squad + 1);
		if (!strcmp(binding->name, name)) return extraction_squad_prompt;
	}
	return NULL;
}

wchar_t const *extraction_control_prompt(long control_index)
{
	struct object_datum const *control = object_try_and_get_and_verify_type(control_index, _object_mask_control);
	short squad = NONE;

	if (!control) return NULL;
	if (game_connection() == _game_connection_network_client && extraction_regional_hud_active())
		return extraction_regional_control_prompt(control->object.name_index);
	return extraction_control_label(control->object.name_index, &squad);
}

static char const *extraction_field_route(struct extraction_run const *run, struct player_datum const *player,
	boolean ground, long *call);
static boolean extraction_control_use(long control_index, long unit_index, boolean field_binding);

static boolean extraction_transport_arrival_ready(short faction, long vehicle_index);

static void extraction_ride_label(struct extraction_run const *run, short faction, char *label, unsigned long size)
{
	snprintf(label, size, run->booked_fare ? "Cancel %s to %s | %lu cr held" : "Book %s to %s | %lu cr",
		faction ? "Spirit" : "Pelican", extraction.pools.destinations[faction], extraction.pools.fares[faction]);
}

static boolean extraction_ride_hull_live(long ship)
{
	struct unit_datum const *hull = ship == NONE ? NULL : object_try_and_get_and_verify_type(ship, _object_mask_vehicle);
	return hull && hull->object.body_vitality > 0.0f && !TEST_FLAG(hull->object.damage_flags, _object_dead_bit) &&
		!extraction_unit_pending_death(hull);
}

static boolean extraction_ride_ticket(struct extraction_run const *run, short faction, long ship)
{
	return run->booked_fare && run->booked_ship == ship && run->booked_faction == faction &&
		VALID_INDEX(faction, 2) && extraction_ride_hull_live(ship) &&
		run->booked_fare == extraction.pools.fares[faction] && run->gear.record.credits >= run->booked_fare;
}

static boolean extraction_ride_offered(struct extraction_run const *run, struct player_datum const *player)
{
	short faction = extraction_faction((short)player->team_index);
	if (!VALID_INDEX(faction, 2) || !extraction.pools.fares[faction] || extraction.survival ||
		run->phase != _extraction_deployed || run->field_reached) return FALSE;

	/* The walk from HQ to the aircraft may cross a gap between volumes.
	 * Keep cancellation available in the same region, never a new sale. */
	if (run->booked_fare)
		return extraction_ride_ticket(run, faction, run->booked_ship) &&
			object_get_regional_bsp(player->unit_index) == object_get_regional_bsp(run->booked_ship);
	return extraction_in_faction_hub(faction, player->unit_index) ||
		extraction_transport_at_return(faction, player->unit_index);
}

static boolean extraction_field_player_ready(struct extraction_run const *run, struct player_datum const *player)
{
	struct unit_datum const *unit;
	if ((run->phase != _extraction_deployed && run->phase != _extraction_activating && run->phase != _extraction_ready) ||
		!extraction_call_owner_current(run, player) ||
		(extraction_at_hub(player->unit_index) && !extraction_ride_offered(run, player))) return FALSE;
	unit = object_try_and_get_and_verify_type(player->unit_index, _object_mask_biped);
	return unit && unit->unit.player_index == run->player && unit->object.parent_object_index == NONE &&
		extraction_faction((short)player->team_index) != NONE &&
		extraction_faction((short)player->team_index) == extraction_faction(unit->object.owner_team_index) &&
		!TEST_FLAG(unit->object.damage_flags, _object_dead_bit) && !extraction_unit_pending_death(unit) &&
		!extraction_medical_incapacitated(player->unit_index);
}

static char const *extraction_current_task(struct extraction_run const *run)
{
	if (VALID_INDEX(run->squad, NUMBEROF(extraction.squads)) &&
		run->squad_operation == extraction.squads[run->squad].operation && extraction.squads[run->squad].task[0])
		return extraction.squads[run->squad].task;
	return NULL;
}

static char const *extraction_field_objective(struct extraction_run const *run)
{
	struct player_datum const *player = player_try_and_get(run->player);
	short faction = player ? extraction_faction((short)player->team_index) : NONE;

	if (run->phase == _extraction_ready)
	{
		if (run->ground_evacuation) return "Reach HQ on foot or dismount there. Gear banks automatically.";
		struct unit_datum const *unit = player ? unit_try_and_get(player->unit_index) : NULL;
		if (run->dropship != NONE && unit && unit->object.parent_object_index == run->dropship)
			return "Stay aboard. Gear and rewards are settled at headquarters.";
		if (!VALID_INDEX(faction, 2) || extraction.dropship_names[faction] == NONE)
			return "Reach the return point alive.";
		return extraction.dropship_hover_transfer[faction] ?
			"Go to pickup. Board when the dropship holds its hover." :
			"Go to pickup. Board when the dropship lands.";
	}
	if (run->phase == _extraction_activating) return "Stay in the call zone until evacuation is ready.";
	if (!run->field_reached && VALID_INDEX(faction, 2) && extraction.pools.fares[faction] &&
		!run->booked_fare && player && extraction_in_faction_hub(faction, player->unit_index))
		return run->gear.record.credits < extraction.pools.fares[faction] ?
			"Not enough credits for a flight. Travel on foot or by vehicle." :
			"Choose Transport to book a ride or leave by ground.";
	if (!run->field_reached && VALID_INDEX(faction, 2) && extraction.dropship_boarding_groups[faction] != NONE &&
		(!extraction.pools.fares[faction] || run->booked_fare))
		return faction ? "Board a Spirit passenger seat to reach the mission area." :
			"Board a Pelican passenger seat to reach the mission area.";
	if (extraction_squad_objectives_ready(run))
		return "Objectives ready. Recover loot, then press Action at the evacuation marker.";
	if (extraction_current_task(run)) return extraction_current_task(run);
	return "Follow your mission waypoint. Complete the objective before calling evacuation.";
}

#if defined(HALO_GAME_BROWSER) && defined(HALO_GUIDE) && !defined(HALO_WEB)
static struct extraction_run *extraction_terminal_run(long player_index, long unit_index, long control_index)
{
	long slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index);
	struct player_datum const *player;
	struct unit_datum const *unit;
	struct object_datum const *control;
	struct extraction_run *run;
	short faction, service, name;
	byte owner[GEAR_ID_BYTES];

	if (player_index == NONE || !VALID_INDEX(slot, NUMBEROF(extraction_runs)) || extraction.suspended ||
		cinematic_in_progress() || !game_in_progress() || game_connection() == _game_connection_network_client)
		return NULL;
	player = player_try_and_get(player_index);
	if (!player || player->quit_out_of_game || player->local_player_index != 0 ||
		player->unit_index != unit_index) return NULL;
	run = &extraction_runs[slot];
	if (control_index == NONE)
		return extraction_owns_map() && run->player == player_index && extraction_field_player_ready(run, player) ? run : NULL;
	if (player->action_result != _player_action_result_touch_device || player->action_object_index != control_index)
		return NULL;
	unit = object_try_and_get_and_verify_type(unit_index, _object_mask_biped);
	control = object_try_and_get_and_verify_type(control_index, _object_mask_control);
	if (!unit || !control || unit->unit.player_index != player_index || unit->object.parent_object_index != NONE ||
		TEST_FLAG(unit->object.damage_flags, _object_dead_bit) || extraction_unit_pending_death(unit) ||
		extraction_medical_incapacitated(unit_index) || !device_can_change_position(control_index) || !extraction_at_hub(unit_index))
		return NULL;
	if (scenario_uses_regional_gameplay(global_scenario) &&
		object_get_regional_bsp(unit_index) != object_get_regional_bsp(control_index)) return NULL;
	name = control->object.name_index;
	service = extraction_hub_control(name, &faction);
	if (service == _extraction_hub_loadout_control)
	{
		if (extraction_faction((short)player->team_index) != faction ||
			extraction_faction(unit->object.owner_team_index) != faction ||
			!extraction_in_faction_hub(faction, unit_index)) return NULL;
	}
	else if (name != extraction.loadout_name) return NULL;
	if (run->player != player_index || !run->gear.opened || run->gear.record.phase != _gear_idle ||
		(run->phase != _extraction_hub && run->phase != _extraction_lost && run->phase != _extraction_returned) ||
		extraction_resolve_owner(player, player_index, owner) || memcmp(run->owner, owner, GEAR_ID_BYTES))
		return NULL;
	return run;
}

boolean extraction_terminal_take_report(long player, long unit, long control)
{
	struct extraction_run *run = control != NONE ? extraction_terminal_run(player, unit, control) : NULL;
	return run && extraction_take_mission_report(run);
}

boolean extraction_terminal_active(long player, long unit, long control)
{
	return extraction_terminal_run(player, unit, control) != NULL;
}

static void extraction_terminal_wallet_view(struct extraction_run *run, struct extraction_terminal_view *view)
{
	struct player_datum const *player = player_try_and_get(run->player);
	short faction = player ? extraction_faction((short)player->team_index) : NONE;
	struct extraction_supply_order const *order =
		VALID_INDEX(faction, NUMBEROF(extraction_supply_orders)) ? &extraction_supply_orders[faction] : NULL;
	view->credits = run->gear.record.credits - MIN(run->gear.record.credits, run->booked_fare);
	view->supply_available = order && order->enabled;
	view->supply_status = view->supply_available ? run->supply_status : NULL;
	view->supply_pending = view->supply_available && order->active;
	view->supply_owned = view->supply_pending && extraction_supply_buyer(order, faction) == run;
}

static void extraction_terminal_products(struct extraction_run *run, struct extraction_terminal_view *view)
{
	short faction = extraction_faction((short)player_get(run->player)->team_index);
	view->supply_count = view->supply_available ? extraction_product_count(faction) : 0;
	view->products = view->supply_count ? extraction_products(faction) : NULL;
	for (short i = 0; i < view->supply_count; i++)
		view->supply_icons[i] = view->products[i].group == WEAPON_DEFINITION_TAG ?
			extraction_supply_definition(faction, i) : NONE;
}

static void extraction_terminal_field_status(struct extraction_run const *run, struct player_datum const *player,
	struct extraction_terminal_view *view)
{
	view->field_ground_reason = extraction_field_route(run, player, TRUE, NULL);
	view->field_air_reason = extraction_field_route(run, player, FALSE, NULL);
	view->field_air_ready = run->phase == _extraction_ready && !run->ground_evacuation;
	view->field_objective = extraction_field_objective(run);
	view->ride_label[0] = 0;
	view->held_fare = run->booked_fare;
	if (extraction_ride_offered(run, player))
		extraction_ride_label(run, extraction_faction((short)player->team_index), view->ride_label, sizeof(view->ride_label));
}

boolean extraction_terminal_read_wallet(long player, long unit, long control, struct extraction_terminal_view *view)
{
	struct extraction_run *run = extraction_terminal_run(player, unit, control);
	if (!run || view->generation != run->gear.record.generation) return FALSE;
	extraction_terminal_wallet_view(run, view);
	if (control == NONE) extraction_terminal_field_status(run, player_get(player), view);
	return TRUE;
}

boolean extraction_terminal_read(long player, long unit, long control, struct extraction_terminal_view *view)
{
	struct extraction_run *run = extraction_terminal_run(player, unit, control);
	struct game_modes_inventory loadout;
	short index, faction;
	if (!run) return FALSE;
	if (control == NONE)
	{
		view->generation = run->gear.record.generation;
		extraction_terminal_wallet_view(run, view);
		extraction_terminal_field_status(run, player_get(player), view);
		view->count = view->report_pages = view->squad_count = 0;
		view->overshields_enabled = TRUE;
		extraction_carried_read(run, unit, &view->carried);
		extraction_terminal_products(run, view);
		return TRUE;
	}
	faction = extraction_faction((short)player_get(player)->team_index);
	view->squad_count = 0;
	view->selected_squad = run->squad;
	for (index = 0; index < EXTRACTION_SQUADS && view->squad_count < NUMBEROF(view->squads); index++)
		if (extraction_hub_squad_available(faction, index))
		{
			view->mission_titles[view->squad_count] = extraction.squads[index].title;
			view->mission_briefings[view->squad_count] = extraction.squads[index].briefing;
			view->squads[view->squad_count++] = index;
		}
	view->generation = run->gear.record.generation;
	extraction_terminal_wallet_view(run, view);
	extraction_terminal_products(run, view);
	view->count = run->gear.record.count;
	view->overshields_enabled = extraction_owns_map();
	view->overshields = view->overshields_enabled ? run->gear.record.overshields : 0;
	view->camouflage = view->overshields_enabled ? run->gear.record.camouflage : 0;
	extraction_carried_read(run, unit, &view->carried);
	memcpy(view->grenades, run->gear.record.grenades, sizeof(view->grenades));
	for (index = 0; index < view->count; index++)
	{
		struct gear_item const *item = &run->gear.record.items[index];
		struct extraction_terminal_item *entry = &view->items[index];
		snprintf(entry->name, sizeof(entry->name), "%s", extraction_item_name(item->equipment.tag_path));
		entry->definition = tag_loaded(WEAPON_DEFINITION_TAG, item->equipment.tag_path);
		entry->loaded = item->equipment.rounds_loaded[0];
		entry->spare = item->equipment.rounds_reserve[0];
		entry->available = gear_item_available(&run->gear, item);
		entry->recovered = item->recovered;
		short limits[2];
		struct gear_ammo const *stack = gear_ammo_find(&run->gear.record, index);
		entry->loose_rounds = stack ? (long)stack->rounds[0] + stack->rounds[1] : 0;
		entry->can_bank_ammo = entry->can_refill_ammo = FALSE;
		if (entry->available && extraction_ammo_limits(item, limits))
			for (short i = 0; i < 2; ++i)
			{
				short reserve = item->equipment.rounds_reserve[i];
				if (limits[i] <= 0 || reserve > limits[i]) continue;
				if (reserve && (stack ? stack->rounds[i] < 32767 : run->gear.record.ammo_count < GEAR_CAPACITY))
					entry->can_bank_ammo = TRUE;
				if (stack && stack->rounds[i] && reserve < limits[i]) entry->can_refill_ammo = TRUE;
			}
	}
	view->report_pages = MIN(extraction_report_pages(run), EXTRACTION_REPORT_MAX_PAGES);
	for (index = 0; index < view->report_pages; index++)
	{
		char lines[3][EXTRACTION_REPORT_LINE_LENGTH];
		extraction_report_lines(run, index, lines);
		view->report_definitions[index] = index > 0 && index <= run->report.weapon_count && run->report.ready ?
			tag_loaded(WEAPON_DEFINITION_TAG, run->report.weapons[index - 1].tag_path) : NONE;
		if (!index) memcpy(view->report_title, lines[0], sizeof(view->report_title));
		memcpy(view->report[index], &lines[1], sizeof(view->report[index]));
	}
	view->primary[0] = view->secondary[0] = 0;
	if (!run->gear.pending && game_modes_inventory_grenade_room(player, run->gear.grenade_room) &&
		extraction_loadout(run, &loadout, TRUE, GEAR_LOADOUT_WEAPONS, NULL))
	{
		if (loadout.weapon_count > 0)
			snprintf(view->primary, sizeof(view->primary), "%s", extraction_item_name(loadout.weapons[0].tag_path));
		if (loadout.weapon_count > 1)
			snprintf(view->secondary, sizeof(view->secondary), "%s", extraction_item_name(loadout.weapons[1].tag_path));
	}
	return TRUE;
}

#endif

static char const *extraction_apply_field_action(struct extraction_run *run, struct player_datum const *player,
	unsigned long generation, enum extraction_terminal_action action, long index)
{
	long unit = player->unit_index;
	if (!extraction_field_player_ready(run, player)) return "Field kit unavailable.";
	if (run->gear.record.generation != generation) return "Inventory changed. Review the updated list.";
	if (action == _extraction_terminal_supply_buy || action == _extraction_terminal_supply_cancel)
		return extraction_supply_action(run, extraction_faction((short)player->team_index),
			action == _extraction_terminal_supply_cancel, index);
	if (action == _extraction_terminal_book_ride || action == _extraction_terminal_cancel_ride)
	{
		short faction = extraction_faction((short)player->team_index);
		long ship;
		unsigned long fare;
		if (!extraction_ride_offered(run, player)) return "Book at your faction HQ after Deploy.";
		fare = extraction.pools.fares[faction];
		if (action == _extraction_terminal_cancel_ride)
		{
			run->booked_fare = 0;
			run->ride_boarded = FALSE;
			return "Ride cancelled. No charge.";
		}
		if (run->booked_fare) return "Ride already booked.";
		if (extraction.dropship_names[faction] == NONE) return "No passenger aircraft.";
		ship = object_index_from_name_index(extraction.dropship_names[faction]);
		if (!extraction_ride_hull_live(ship) ||
			!extraction_transport_at_return(faction, ship) || extraction_transport_at_field(faction, ship) ||
			!extraction_transport_arrival_ready(faction, ship)) return "Wait for your aircraft at HQ. No charge.";
		if (!gear_can_spend_credits(&run->gear, fare)) return "Insufficient available credits. Travel on foot or by vehicle.";
		run->fare_retry = FALSE;
		run->booked_fare = fare;
		run->booked_ship = ship;
		run->booked_faction = faction;
		run->ride_boarded = FALSE;
		return faction ? "Spirit booked. Board at HQ. Pay on arrival." : "Pelican booked. Board at HQ. Pay on arrival.";
	}
	if (action == _extraction_terminal_field_weapon)
	{
		struct unit_datum *body = unit_get(unit);
		short slot;
		for (slot = 0; slot < NUMBEROF(body->unit.weapon_object_indices); slot++)
			if (index != NONE && body->unit.weapon_object_indices[slot] == index && unit_can_use_weapon(unit, index))
			{
				body->unit.desired_weapon_index = slot;
				return "Weapon selected.";
			}
		return "Carried weapon unavailable.";
	}
	if (action == _extraction_terminal_field_powerup)
		return (index == 2 || index == 3) && player_activate_extraction_powerup(run->player, index == 3) ?
			"Powerup activated." : "Powerup unavailable.";
	if (action == _extraction_terminal_field_evac && (index == 0 || index == 1))
	{
		long call;
		char const *reason = extraction_field_route(run, player, index == 1, &call);
		if (reason) return reason;
		if (!extraction_control_use(call, unit, TRUE))
		{
			control_apply_touch_effect(call);
			return "Evacuation requested.";
		}
		return "Evacuation unavailable. Check the objective and call zone.";
	}
	return "Use your base terminal for banking and deployment.";
}

#if defined(HALO_GAME_BROWSER) && defined(HALO_GUIDE) && !defined(HALO_WEB)
char const *extraction_terminal_apply(long player, long unit, long control, unsigned long generation,
	enum extraction_terminal_action action, long index, short grenade_type)
{
	struct extraction_run *run = extraction_terminal_run(player, unit, control);
	if (!run) return "Terminal unavailable. Gear kept.";
	if (control != NONE) return extraction_apply_gear_action(run, unit, generation, action, index, grenade_type);
	return extraction_apply_field_action(run, player_get(player), generation, action, index);
}
#endif

static boolean extraction_control_use(long control_index, long unit_index, boolean field_binding)
{
	struct object_datum *control;
	struct unit_datum *unit;
	struct player_datum *player;
	struct extraction_run *run;
	long slot;
	short faction, squad = NONE, call_name, hub_faction, hub_service;
	boolean in_hub, activation, ground;

	control = object_try_and_get_and_verify_type(control_index, _object_mask_control);
	if (!control || !extraction_control_label(control->object.name_index, &squad)) return FALSE;
	ground = control->object.name_index == extraction.ground_calls[0] ||
		control->object.name_index == extraction.ground_calls[1];
	activation = ground || control->object.name_index == extraction.activate_name ||
		control->object.name_index == extraction.dropship_activate_names[0] ||
		control->object.name_index == extraction.dropship_activate_names[1];
	if (extraction.suspended || cinematic_in_progress() ||
		(extraction.survival && coop_enemies_firefight_outcome() != 0 && control->object.name_index != extraction.debrief_name)) return TRUE;
	/* Recheck authored power, usability and one-use locks on the host before
	 * reserving gear or accepting activation. A queued action may be stale. */
	if (field_binding)
	{
		if (!activation || !device_can_change_position_via_binding(control_index) ||
			device_can_change_position(control_index)) return TRUE;
	}
	else if (!device_can_change_position(control_index)) return TRUE;
	unit = (struct unit_datum *)object_try_and_get_and_verify_type(unit_index, _object_mask_biped);
	if (!unit || unit->unit.player_index == NONE || TEST_FLAG(unit->object.damage_flags, _object_dead_bit) ||
		extraction_unit_pending_death(unit) || extraction_medical_incapacitated(unit_index)) return TRUE;
	if (scenario_uses_regional_gameplay(global_scenario))
	{
		short bsp = object_get_regional_bsp(unit_index);
		if (bsp == NONE || object_get_regional_bsp(control_index) != bsp)
			return TRUE;
	}
	player = player_try_and_get(unit->unit.player_index);
	slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(unit->unit.player_index);
	if (!player || player->unit_index != unit_index || player->quit_out_of_game || !VALID_INDEX(slot, NUMBEROF(extraction_runs))) return TRUE;
	run = &extraction_runs[slot];
	if (run->player != unit->unit.player_index)
	{
		extraction_run_close(run); run->player = unit->unit.player_index;
	}
	in_hub = extraction_at_hub(unit_index);
	hub_service = extraction_hub_control(control->object.name_index, &hub_faction);
	if (hub_service != NONE &&
		(extraction_faction((short)player->team_index) != hub_faction ||
		 extraction_faction(unit->object.owner_team_index) != hub_faction ||
		 !extraction_in_faction_hub(hub_faction, unit_index)))
	{
		extraction_tell(run, "USE YOUR FACTION BASE | This terminal serves the other faction.");
		return TRUE;
	}
	if (squad != NONE)
	{
		extraction_squad_choose(run, player, squad, in_hub);
		return TRUE; /* Membership is per player; do not toggle a shared switch. */
	}
	if (hub_service == _extraction_hub_debrief_control || control->object.name_index == extraction.debrief_name)
	{
		if (!in_hub || unit->object.parent_object_index != NONE)
			extraction_tell(run, "DEBRIEF LOCKED | Read your report on foot at the hub.");
		else if (extraction_open_gear(run, player))
		{
			if (run->discard_deadline && run->gear.pending &&
				run->gear.record.generation == run->discard_generation + 1)
				extraction_discard_choice(run, unit_index, run->discard_stash);
			else if (TEST_FLAG(unit->unit.control_flags, _unit_control_crouch_modifier_bit))
				extraction_discard_choice(run, unit_index, TRUE);
			else
			{
				run->discard_deadline = 0;
				extraction_debrief(run);
			}
		}
		return TRUE; /* Per-player pages never toggle a shared native device. */
	}
	for (faction = 0; faction < 2; faction++)
		if (hub_service != _extraction_hub_loadout_control && extraction.faction_names[faction] != NONE &&
			control->object.name_index == extraction.faction_names[faction])
		{
			struct game_modes_inventory loadout;
			short team = faction ? _game_team_covenant : _game_team_human;
			short dropped = 0;
			short variant = extraction.faction_variants[faction];
			long biped = extraction.faction_bipeds[faction];
			boolean native_body = biped == NONE && extraction.faction_bipeds[1 - faction] != NONE;

			if (global_scenario->type == _scenario_type_multiplayer)
			{
				/* Team selection and body spawn already belong to the native network lobby. */
				if (extraction_faction((short)player->team_index) != faction)
					extraction_tell(run, "FACTION | Choose Red (UNSC) or Blue (Covenant) in the lobby.");
				else
					extraction_tell(run, faction ? "COVENANT | Use your base's deployment terminal." :
						"UNSC | Use your base's deployment terminal.");
				return TRUE;
			}
			if (run->squad != NONE && extraction_faction((short)player->team_index) != faction)
			{
				extraction_tell(run, "LEAVE SQUAD FIRST | Change faction at the hub, then join a compatible squad."); return TRUE;
			}
			if (!in_hub || unit->object.parent_object_index != NONE || unit->unit.grenade_throw_state != _unit_grenade_throw_idle ||
				(run->phase != _extraction_hub && run->phase != _extraction_lost && run->phase != _extraction_returned))
			{
				extraction_tell(run, "FACTION LOCKED | Choose on foot at the hub before deployment or after settling a run.");
				return TRUE;
			}
			if ((extraction.dropship_names[0] != NONE || extraction.dropship_names[1] != NONE) &&
				extraction.dropship_names[faction] == NONE)
			{
				extraction_tell(run, "FACTION UNAVAILABLE | This operation has no extraction transport for that side.");
				return TRUE;
			}
			if (!extraction_open_gear(run, player) || run->gear.record.phase != _gear_idle ||
				!game_modes_inventory_grenade_room(run->player, run->gear.grenade_room) || !gear_loadout(&run->gear, &loadout, TRUE) ||
				!game_modes_inventory_starting_profile(extraction.faction_profiles[faction], GEAR_LOADOUT_WEAPONS,
					run->gear.grenade_room, &loadout))
			{
				extraction_block(run, "FACTION UNAVAILABLE | Starter equipment is unavailable or stash recovery is pending. No equipment granted.");
				return TRUE;
			}
			/* A one-sided body override still needs a way back to the map's
			 * native player body. The ordinary respawn uses this same tag. */
			if (native_body)
			{
				struct game_globals *globals = scenario_get_game_globals();
				if (globals && globals->player_information.count > 0)
				{
					struct game_globals_player_information const *info =
						TAG_BLOCK_GET_ELEMENT(&globals->player_information, 0, struct game_globals_player_information);
					biped = info->player_unit.index;
				}
				variant = 0;
			}
			if ((native_body && biped == NONE) ||
				(biped != NONE &&
				 (!native_body || unit->definition_index != biped ||
				  extraction_faction(unit->object.owner_team_index) != faction) &&
				 !game_modes_player_change_biped(run->player, biped, variant, team,
					extraction.faction_profiles[faction], &run->gear, &dropped)))
			{
				extraction_block(run, "CHARACTER UNAVAILABLE | Check compatible loadout. Carried gear remains with you or beside the terminal.");
				return TRUE;
			}
			unit = unit_get(player->unit_index);
			/* Reuse native allegiance and its existing object replication. Never
			 * attach a new AI controller or change the whole encounter's team. */
			extraction_set_player_team(player, unit, team);
			run->discard_deadline = 0; run->loadout_seen = FALSE; run->blocked = FALSE; run->dropship = NONE;
			extraction_tell(run, faction ?
				(extraction.dropship_names[1] != NONE ?
					"COVENANT SELECTED | Recovered gear takes priority over the starter kit. Evacuate aboard your Spirit." :
					"COVENANT SELECTED | Recovered gear takes priority over the starter kit. This operation returns through the hub.") :
				(extraction.dropship_names[0] != NONE ?
					"UNSC SELECTED | Recovered gear takes priority over the starter kit. Evacuate aboard your Pelican." :
					"UNSC SELECTED | Recovered gear takes priority over the starter kit. This operation returns through the hub."));
			if (dropped) extraction_tell(run, "FACTION SELECTED | Incompatible carried weapons are beside you. Saved gear is unchanged.");
			return TRUE; /* Per-player choice, not a shared device-position flag. */
		}
	/* The single HQ terminal also serves returning players. An active
	 * deployment cannot reopen the stash or start another operation. */
	if ((hub_service == _extraction_hub_loadout_control || control->object.name_index == extraction.loadout_name) &&
		in_hub && !extraction.survival &&
		(run->phase == _extraction_deployed || run->phase == _extraction_activating ||
		 run->phase == _extraction_ready || run->phase == _extraction_settling))
	{
		if (run->phase == _extraction_settling)
			extraction_tell(run, "BANKING IN PROGRESS | Your gear is secured. Wait for the bank confirmation.");
		else if (extraction_call_owner_current(run, player))
		{
			if (run->phase == _extraction_deployed && extraction_ride_offered(run, player) && !run->booked_fare)
				extraction_tell(run, "DEPLOYED | Hold Reload or Light and press Action. Choose Transport to book a ride, or go by ground.");
			else if (run->phase == _extraction_deployed && run->field_reached && extraction_squad_objectives_ready(run))
				extraction_tell(run, "EVACUATION REQUIRED | Return to the field marker and press Action. Wait for the signal before returning.");
			else
				extraction_tell(run, extraction_field_objective(run));
		}
		return TRUE;
	}
	if ((hub_service == _extraction_hub_loadout_control || control->object.name_index == extraction.loadout_name) && in_hub &&
		(run->phase == _extraction_hub || run->phase == _extraction_lost || run->phase == _extraction_returned))
	{
		if (extraction_open_gear(run, player))
		{
			boolean store = extraction.regional_receipt_valid &&
				extraction_store_faction(control->object.name_index) != NONE;
			run->stash_preview = FALSE;
			if (!run->gear.pending && run->discard_stash) run->discard_deadline = 0;
			/* Standing cancels a preview, but cannot undo an already published
			 * confirmed deletion. Finish only that exact pending transaction. */
			if (run->discard_deadline && run->gear.pending &&
				run->gear.record.generation == run->discard_generation + 1)
			{
				if (!gear_discard(&run->gear, run->discard_id, run->discard_generation))
				{
					extraction_block(run, "DISCARD PENDING | Already confirmed; retry this terminal to finish saving.");
					return TRUE;
				}
				run->discard_deadline = 0; run->blocked = FALSE;
				extraction_tell(run, "DISCARD COMPLETE | The previously confirmed weapon was removed.");
				extraction_loadout_notice(run);
				return TRUE;
			}
#if defined(HALO_GAME_BROWSER) && defined(HALO_GUIDE) && !defined(HALO_WEB)
			if (player->local_player_index == 0 && !run->gear_browser &&
				!run->discard_deadline && !TEST_FLAG(unit->unit.control_flags, _unit_control_crouch_modifier_bit) &&
				!update_client_loadout_modifier_held(unit->unit.player_index) &&
				extraction_terminal_active(run->player, unit_index, control_index) &&
				ui_widget_request_extraction_terminal(run->player, unit_index, control_index, store))
				return TRUE;
#endif
			/* A shared screen or guest cannot take the first local controller.
			 * Use the host-owned HUD workflow for that specific player. */
			if (store || run->hud_bank.page != _extraction_bank_closed ||
				((player->local_player_index == NONE || local_player_get_next(0) != NONE) &&
				 !run->gear_browser && !run->discard_deadline &&
				 !TEST_FLAG(unit->unit.control_flags, _unit_control_crouch_modifier_bit) &&
				 !update_client_loadout_modifier_held(unit->unit.player_index)))
			{
				extraction_hud_bank(run, unit_index, control_index,
					TEST_FLAG(unit->unit.control_flags, _unit_control_crouch_modifier_bit),
					update_client_loadout_modifier_held(unit->unit.player_index), store);
				return TRUE;
			}
			if (run->gear_browser || (TEST_FLAG(unit->unit.control_flags, _unit_control_crouch_modifier_bit) &&
				update_client_loadout_modifier_held(unit->unit.player_index)))
			{
				run->discard_deadline = 0;
				extraction_manage_gear(run, unit_index, TEST_FLAG(unit->unit.control_flags, _unit_control_crouch_modifier_bit),
					update_client_loadout_modifier_held(unit->unit.player_index));
				return TRUE;
			}
			if (TEST_FLAG(unit->unit.control_flags, _unit_control_crouch_modifier_bit))
			{
				extraction_discard_choice(run, unit_index, FALSE);
				return TRUE;
			}
			if (run->discard_deadline)
			{
				run->discard_deadline = 0;
				extraction_tell(run, "DISCARD CANCELLED | Your stored gear is safe.");
				extraction_loadout_notice(run);
				return TRUE;
			}
			if (run->loadout_seen && !gear_cycle_loadout(&run->gear,
				update_client_loadout_modifier_held(unit->unit.player_index) ? 1 : 0))
			{
				extraction_block(run, "LOADOUT CHOICE PENDING | Retry this terminal to confirm the saved choice before deploying.");
				return TRUE;
			}
			run->loadout_seen = TRUE;
			extraction_loadout_notice(run);
		}
		return TRUE;
	}
	if (hub_service == _extraction_hub_deploy_control || control->object.name_index == extraction.deploy_name)
	{
		if (in_hub)
		{
			if (run->phase == _extraction_hub || run->phase == _extraction_lost || run->phase == _extraction_returned)
			{
				/* Signal HaloScript only after granting the reserved loadout. */
				return !extraction_deploy(run, player, !update_client_loadout_modifier_held(unit->unit.player_index), GEAR_LOADOUT_WEAPONS);
			}
			if (run->phase == _extraction_deployed || run->phase == _extraction_activating || run->phase == _extraction_ready)
			{
				char status[128];
				if (!extraction_call_owner_current(run, player)) return TRUE;
				snprintf(status, sizeof(status), "DEPLOYMENT ACTIVE | %s", extraction_field_objective(run));
				extraction_tell(run, status);
			}
		}
		return TRUE;
	}
	if (!activation) return TRUE;
	faction = extraction_faction(unit->object.owner_team_index);
	call_name = VALID_INDEX(faction, 2) && extraction.dropship_activate_names[faction] != NONE ?
		extraction.dropship_activate_names[faction] : extraction.activate_name;
	if (ground)
	{
		if (!VALID_INDEX(faction, 2) || faction != extraction_faction((short)player->team_index) ||
			control->object.name_index != extraction.ground_calls[faction])
		{
			extraction_tell(run, "WRONG EVACUATION POINT | Use your faction's ground evacuation terminal.");
			return TRUE;
		}
		if (unit->object.parent_object_index != NONE || !extraction_at_ground_zone(faction, unit_index))
			return TRUE;
	}
	else if (control->object.name_index != call_name ||
		((extraction.dropship_activate_names[0] != NONE || extraction.dropship_activate_names[1] != NONE) &&
			(faction == NONE || faction != extraction_faction((short)player->team_index) ||
				extraction.dropship_names[faction] == NONE)))
	{
		extraction_tell(run, "WRONG LANDING ZONE | Use your faction's extraction terminal.");
		return TRUE;
	}
	if (!ground && !extraction_at_call_zone(faction, unit_index)) return TRUE;
	if (!extraction_squad_objectives_ready(run))
	{
		if (!ground && run->phase == _extraction_deployed && !run->field_reached && VALID_INDEX(faction, 2) &&
			(!extraction.pools.fares[faction] || run->booked_fare) &&
			extraction.dropship_names[faction] != NONE && extraction.dropship_boarding_groups[faction] != NONE)
			extraction_tell(run, faction ? "INSERTION PENDING | Board the Spirit at your base and ride to the field." :
				"INSERTION PENDING | Board the Pelican at your base and ride to the field.");
		else if (extraction_current_task(run)) extraction_tell(run, extraction_current_task(run));
		else
			extraction_tell(run, "OBJECTIVES INCOMPLETE | Follow your mission waypoint before calling evacuation.");
		return TRUE;
	}
	if (extraction_can_activate(run, ground) && run->unit == unit_index)
	{
		if (!extraction_begin_activation(run, player, ground)) return TRUE;
		if (!ground) extraction_begin_squad_activation(run, faction);
		return FALSE;
	}
	if (!ground && !run->ground_evacuation && run->phase == _extraction_ready && run->unit == unit_index &&
		unit->object.parent_object_index == NONE &&
		(extraction.dropship_names[0] != NONE || extraction.dropship_names[1] != NONE))
	{
		/* An earlier flight may have departed with another crew. Reuse the
		 * authored call control without another countdown or gear transaction. */
		if (faction == NONE || extraction.dropship_names[faction] == NONE)
		{
			extraction_tell(run, "TRANSPORT UNAVAILABLE | This operation has no dropship for your faction. Gear remains at risk.");
			return TRUE;
		}
		if (!extraction_call_owner_current(run, player)) return TRUE;
		run->dropship = NONE;
		extraction_begin_squad_activation(run, faction);
		extraction_tell(run, "TRANSPORT RECALLED | Wait for your assigned dropship, then board at the landing zone. Gear remains at risk.");
		return FALSE;
	}
	return TRUE;
}

boolean extraction_control_touched(long control_index, long unit_index)
{
	return extraction_control_use(control_index, unit_index, FALSE);
}

/* Membership and the exact live native binding are both needed; the
 * Not Usable flag opts this specific route into an in-zone Action. */
static long extraction_field_call(short name, boolean present)
{
	struct control_datum const *control;
	long object;

	if (!present || name == NONE) return NONE;
	object = object_index_from_name_index(name);
	control = control_try_and_get(object);
	return control && control->object.name_index == name &&
		device_can_change_position_via_binding(object) && !device_can_change_position(object) ? object : NONE;
}

/* One host decision for the panel, remote HUD and the actual call. A
 * successful preview grants no authority. Re-evaluate when Action is used. */
static char const *extraction_field_route(struct extraction_run const *run, struct player_datum const *player,
	boolean ground, long *call)
{
	short faction = extraction_faction((short)player->team_index);
	long target;

	if (call) *call = NONE;
	if (!VALID_INDEX(faction, 2)) return "Join a faction first.";
	if (!(ground ? extraction.field_use_ground[faction] : extraction.field_use_air[faction]))
		return "No Field Kit route.";
	if (!extraction_squad_objectives_ready(run)) return "Finish the objective.";
	if (run->phase == _extraction_activating) return "Hold the call zone.";
	if (run->phase == _extraction_ready && run->ground_evacuation) return "Return to HQ.";
	if (!extraction_can_activate(run, ground) && (ground || run->phase != _extraction_ready))
		return "Call already active.";
	if (ground ? !extraction_at_ground_zone(faction, player->unit_index) :
		!extraction_at_call_zone(faction, player->unit_index))
		return ground ? "Enter ground zone." : "Enter pickup zone.";
	target = extraction_field_call(ground ? extraction.ground_calls[faction] :
		extraction.dropship_activate_names[faction], TRUE);
	if (target == NONE) return "Call control offline.";
	if (call) *call = target;
	return NULL;
}

/* Use the real menu-only aircraft anchor as a waypoint. Ground call flags
 * can be outside the aircraft activation volume even in the same region. */
static long extraction_air_call_waypoint(short faction, long unit)
{
	short zone = extraction.dropship_zones[faction];
	long call = extraction_field_call(extraction.dropship_activate_names[faction],
		extraction.field_use_air[faction] && zone != NONE);
	struct control_datum const *control = control_try_and_get(call);

	if (!control || !extraction_field_control_in_region(control->object.name_index, unit) ||
		!scenario_trigger_volume_test_point(zone, &control->object.position))
		return NONE;
	return call;
}

static boolean extraction_field_calls_apply(struct extraction_run *run, struct player_datum const *player,
	unsigned long control_flags)
{
	short faction = extraction_faction((short)player->team_index);
	struct unit_datum const *unit = object_try_and_get_and_verify_type(player->unit_index, _object_mask_biped);
	long air = NONE, ground = NONE, call;
	byte offers;
	boolean pressed = TEST_FLAG(control_flags, _unit_control_action_bit);
	boolean new_press = pressed && !run->field_use_held;

	run->field_use_held = pressed;
	if (VALID_INDEX(faction, 2) && (extraction.field_use_air[faction] || extraction.field_use_ground[faction]) &&
		unit && run->unit == player->unit_index &&
		unit->unit.player_index == run->player && unit->object.parent_object_index == NONE &&
		extraction_faction(unit->object.owner_team_index) == faction &&
		!TEST_FLAG(unit->object.damage_flags, _object_dead_bit) && !extraction_unit_pending_death(unit) &&
		!extraction_medical_incapacitated(player->unit_index) &&
		(run->phase == _extraction_deployed || (run->phase == _extraction_ready && !run->ground_evacuation)) &&
		extraction_squad_objectives_ready(run))
	{
		extraction_field_route(run, player, TRUE, &ground);
		extraction_field_route(run, player, FALSE, &air);
	}
	offers = (air != NONE ? 1 : 0) | (ground != NONE ? 2 : 0);
	if (run->field_call_offers != offers)
	{
		run->field_call_offers = offers;
		/* During the hold all offers disappear. When they return, the
		 * ready notice has just explained boarding. Do not replace it
		 * with a second request to activate the same flight. */
		if (run->phase != _extraction_ready || air == NONE)
		{
			if (offers == 3) extraction_tell(run, "EVACUATION | Action calls aircraft. Crouch + Action requests ground evacuation.");
			else if (offers == 2) extraction_tell(run, "GROUND EVACUATION | Press Action with no object selected.");
			else if (offers == 1) extraction_tell(run, "AIR EVACUATION | Press Action with no object selected.");
		}
	}
	if (!pressed || !offers || player->action_object_index != NONE ||
		player->action_result != _player_action_result_reload) return FALSE;
	if (new_press)
	{
		call = ground != NONE && (air == NONE || TEST_FLAG(control_flags, _unit_control_crouch_modifier_bit)) ? ground : air;
		if (!extraction_control_use(call, player->unit_index, TRUE))
			control_apply_touch_effect(call);
	}
	return TRUE;
}

/* All peers can use the existing native input and host-directed notices.
 * The displayed action is retained across presses so an inventory mutation
 * cannot silently select a different item. */
static void extraction_field_hud(struct extraction_run *run, struct player_datum const *player,
	boolean modifier, boolean back)
{
	struct extraction_carried_view carried;
	enum extraction_terminal_action action = _extraction_terminal_deposit;
	char label[104];
	char const *feedback = NULL;
	long item = NONE, now = game_time_get();
	short faction = extraction_faction((short)player->team_index);
	short last, row, first_supply;
	boolean supplies = extraction_supply_orders[faction].enabled;
	boolean opening = !run->field_hud.open;

	if (!opening && back)
	{
		run->field_hud.open = FALSE;
		extraction_tell(run, "Field Kit closed.");
		return;
	}
	extraction_carried_read(run, player->unit_index, &carried);
	first_supply = carried.count + 7 + (extraction_ride_offered(run, player) ? 1 : 0);
	last = first_supply + (supplies ? extraction_product_count(faction) + 1 : 0);
	if (opening)
	{
		run->field_hud.open = TRUE;
		run->field_hud.unit = player->unit_index;
		run->field_hud.row = 0;
		run->field_hud.confirm_until = 0;
	}
	else if (!modifier)
	{
		run->field_hud.row = (run->field_hud.row + 1) % last;
		run->field_hud.confirm_until = 0;
	}
	else if (!VALID_INDEX(run->field_hud.row, last))
	{
		run->field_hud.row = 0;
		run->field_hud.confirm_until = 0;
		feedback = "Field inventory changed. Review the current kit.";
	}

	row = run->field_hud.row;
	if (!row) snprintf(label, sizeof(label), "%s", extraction_field_objective(run));
	else if (row <= carried.count)
	{
		struct extraction_terminal_item const *weapon = &carried.items[row - 1];
		action = _extraction_terminal_field_weapon;
		item = weapon->object;
		snprintf(label, sizeof(label), "%.42s | %d loaded / %d spare", weapon->name, weapon->loaded, weapon->spare);
	}
	else if (row < first_supply)
	{
		short entry = row - carried.count - 1;
		if (entry < 2)
			snprintf(label, sizeof(label), "%s grenade | %d carried", entry ? "Plasma" : "Frag", carried.grenades[entry]);
		else if (entry < 4)
		{
			action = _extraction_terminal_field_powerup;
			item = entry;
			snprintf(label, sizeof(label), "Activate %s | %d carried", entry == 2 ? "overshield" : "camouflage",
				entry == 2 ? carried.overshields : carried.camouflage);
		}
		else if (entry == 6)
		{
			action = run->booked_fare ? _extraction_terminal_cancel_ride : _extraction_terminal_book_ride;
		}
		else
		{
			char const *reason = extraction_field_route(run, player, entry != 4, NULL);
			action = _extraction_terminal_field_evac;
			item = entry - 4;
			snprintf(label, sizeof(label), "%s | %s", item ? "Ground evacuation" :
				run->phase == _extraction_ready && !run->ground_evacuation ? "Recall aircraft" : "Emergency aircraft",
				reason ? reason : "available");
		}
	}
	else if (row < first_supply + extraction_product_count(faction))
	{
		struct extraction_supply_product const *product = &extraction_products(faction)[row - first_supply];
		action = _extraction_terminal_supply_buy;
		item = row - first_supply;
		snprintf(label, sizeof(label), "Order %.32s | %lu credits (%lu available)", product->label, product->price,
			run->gear.record.credits - MIN(run->gear.record.credits, run->booked_fare));
	}
	else
	{
		action = _extraction_terminal_supply_cancel;
		snprintf(label, sizeof(label), "Cancel your supply order");
	}

	if (!opening && modifier && !feedback && action != _extraction_terminal_deposit)
	{
		if (action != run->field_hud.action || item != run->field_hud.item ||
			run->field_hud.generation != run->gear.record.generation)
		{
			run->field_hud.confirm_until = 0;
			feedback = "Field inventory changed. Review and select again.";
		}
		else if (action == _extraction_terminal_supply_buy &&
			(!run->field_hud.confirm_until || now > run->field_hud.confirm_until))
		{
			run->field_hud.confirm_after = now + TICKS_PER_SECOND;
			run->field_hud.confirm_until = now + 10 * TICKS_PER_SECOND;
			feedback = "Wait 1s, then repeat Reload/Light + Action to order.";
		}
		else if (action == _extraction_terminal_supply_buy && now < run->field_hud.confirm_after)
			feedback = "Wait before confirming the order.";
		else
		{
			run->field_hud.confirm_until = 0;
			feedback = extraction_apply_field_action(run, player, run->field_hud.generation, action, item);
		}
	}
	/* A booking changes the next choice without changing the gear generation.
	 * Publish the resulting choice so guest and local panels agree. */
	if (action == _extraction_terminal_book_ride || action == _extraction_terminal_cancel_ride)
	{
		action = run->booked_fare ? _extraction_terminal_cancel_ride : _extraction_terminal_book_ride;
		extraction_ride_label(run, faction, label, sizeof(label));
	}
	run->field_hud.action = action;
	run->field_hud.item = item;
	run->field_hud.generation = run->gear.record.generation;
	extraction_tell(run, "Action: next | Reload/Light + Action: select | Crouch + Action: close");
	extraction_tell(run, label);
	if (feedback) extraction_tell(run, feedback);
}

boolean extraction_field_input(long player_index, unsigned long control_flags)
{
	struct player_datum const *player;
	struct extraction_run *run;
	long slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index);

	if (!VALID_INDEX(slot, NUMBEROF(extraction_runs)) || game_connection() == _game_connection_network_client ||
		!extraction.bound || !extraction.admitted || extraction.survival || extraction.suspended ||
		cinematic_in_progress()) return FALSE;
	player = player_try_and_get(player_index);
	run = &extraction_runs[slot];
	if (!player || player->quit_out_of_game || run->player != player_index) return FALSE;
	if (run->field_hud.open && (run->field_hud.unit != player->unit_index || !extraction_field_player_ready(run, player)))
		run->field_hud.open = FALSE;
	if (TEST_FLAG(control_flags, _unit_control_action_bit) && player->action_object_index == NONE &&
		player->action_result == _player_action_result_reload)
	{
		boolean modifier = update_client_loadout_modifier_held(player_index);
		if ((run->field_hud.open || modifier) && extraction_owns_map() && extraction_field_player_ready(run, player))
		{
			if (!run->field_use_held)
			{
#if defined(HALO_GAME_BROWSER) && defined(HALO_GUIDE) && !defined(HALO_WEB)
				if (run->field_hud.open || player->local_player_index != 0 ||
					!ui_widget_request_extraction_terminal(player_index, player->unit_index, NONE, FALSE))
#endif
					extraction_field_hud(run, player, modifier, TEST_FLAG(control_flags, _unit_control_crouch_modifier_bit));
			}
			run->field_use_held = TRUE;
			return TRUE;
		}
	}
	if (!(extraction.field_use_air[0] || extraction.field_use_air[1] ||
		  extraction.field_use_ground[0] || extraction.field_use_ground[1]) || !extraction_owns_map())
	{
		if (!TEST_FLAG(control_flags, _unit_control_action_bit)) run->field_use_held = FALSE;
		return FALSE;
	}
	return extraction_field_calls_apply(run, player, control_flags);
}

static boolean extraction_transport_seat_allowed(struct unit_datum const *vehicle, short seat_index, boolean passenger_only)
{
	struct tag_block const *seats = &unit_definition_get(vehicle->definition_index)->unit.seats;
	if (!VALID_INDEX(seat_index, seats->count)) return FALSE;
	return !passenger_only ||
		!TEST_FLAG(TAG_BLOCK_GET_ELEMENT(seats, seat_index, struct unit_seat)->flags, _unit_seat_driver_bit);
}

/* Native seats, not a trigger/client claim, identify the assigned transport.
 * A named vehicle may be created by HaloScript after the extraction call. */
static long extraction_player_dropship(struct unit_datum const *unit)
{
	short faction, name;
	long index;
	struct unit_datum *vehicle;
	faction = extraction_faction(unit->object.owner_team_index);
	if (faction == NONE) return NONE;
	name = extraction.dropship_names[faction];
	if (name == NONE || unit->unit.parent_seat_index < 0) return NONE;
	index = object_index_from_name_index(name);
	if (index == NONE || unit->object.parent_object_index != index) return NONE;
	vehicle = (struct unit_datum *)object_try_and_get_and_verify_type(index, _object_mask_vehicle);
	if (!vehicle || TEST_FLAG(vehicle->object.damage_flags, _object_dead_bit) || vehicle->object.body_vitality <= 0.0f ||
		extraction_unit_pending_death(vehicle) || !extraction_transport_seat_allowed(vehicle,
			unit->unit.parent_seat_index, extraction.dropship_boarding_groups[faction] != NONE)) return NONE;
	return index;
}

static boolean extraction_transport_hover_ready(long vehicle_index)
{
	struct unit_datum const *vehicle =
		object_try_and_get_and_verify_type(vehicle_index, _object_mask_vehicle);
	return vehicle && vehicle->object.body_vitality > 0.f &&
		!TEST_FLAG(vehicle->object.damage_flags, _object_dead_bit) &&
		!TEST_FLAG(vehicle->object.flags, _object_on_ground_bit) &&
		!extraction_unit_pending_death(vehicle) && vehicle_is_hovering(vehicle_index);
}

static boolean extraction_transport_landed(short faction, long vehicle_index)
{
	boolean at_field;

	/* The last recorded input can have landed while hover or cleanup is
	 * still pending. Wait for native cleanup before accepting touchdown. */
	if (recorded_animation_has_thread(vehicle_index))
		return FALSE;
	at_field = extraction_transport_at_field(faction, vehicle_index);
	if ((extraction.dropship_hover_transfer[faction] && at_field) ||
		(extraction.dropship_hover_home[faction] && extraction_transport_at_return(faction, vehicle_index)))
		return extraction_transport_hover_ready(vehicle_index);
	if (!vehicle_is_landed(vehicle_index))
		return FALSE;

	/* A field-bound Pelican can briefly pass the speed and attitude limits
	 * during its ground roll. Wait for its native rest flag before opening
	 * passenger exits or publishing touchdown to HaloScript. */
	if (vehicle_is_human_plane(vehicle_index) && at_field)
	{
		struct object_datum const *vehicle = object_try_and_get_and_verify_type(vehicle_index, _object_mask_vehicle);
		return vehicle && TEST_FLAG(vehicle->object.flags, _object_at_rest_bit);
	}
	return TRUE;
}

/* A stopped hull can serve another operation after its verified return.
 * The next touchdown still uses the ordinary landing limits. */
static boolean extraction_transport_completed_return(short faction, long vehicle_index)
{
	short zone = extraction.dropship_return_zones[faction];
	return !extraction.suspended && extraction.dropship_return_stop[faction] &&
		zone != NONE && extraction.dropship_completed[faction] == vehicle_index &&
		!recorded_animation_has_thread(vehicle_index) &&
		extraction_transport_at_return(faction, vehicle_index) && vehicle_is_settled_on_return(vehicle_index);
}

static boolean extraction_transport_landing_signal(short faction, long ship)
{
	/* A safe unscheduled touchdown can allow egress without signaling
	 * scripted arrival at the operation's assigned site. */
	if (scenario_uses_regional_gameplay(global_scenario) &&
		!extraction_transport_at_field(faction, ship) && !extraction_transport_at_return(faction, ship))
		return FALSE;
	return extraction_transport_landed(faction, ship) || extraction_transport_completed_return(faction, ship);
}

static boolean extraction_transport_arrival_ready(short faction, long vehicle_index)
{
	/* Older routes can time their own landing. Settlement and release still
	 * wait until recorded playback relinquishes the aircraft. */
	if (extraction.dropship_landing_groups[faction] != NONE)
		return extraction_transport_landed(faction, vehicle_index);
	return !recorded_animation_has_thread(vehicle_index);
}

/* A built-in inert gun unit on a managed transport can occupy its own seat,
 * but cannot make the rest of the hull hostile to an eligible passenger. */
boolean extraction_transport_allows_inactive_attachment(long vehicle_index, struct unit_datum const *attachment)
{
	short faction;
	if (attachment->unit.player_index != NONE || !(attachment->object.body_vitality <= 0.f) ||
		!extraction_requested() || !extraction.bound || !extraction.admitted) return FALSE;
	for (faction = 0; faction < NUMBEROF(extraction.dropship_names); faction++)
		if (extraction.dropship_names[faction] != NONE && extraction.dropship_boarding_groups[faction] != NONE &&
			object_index_from_name_index(extraction.dropship_names[faction]) == vehicle_index) return TRUE;
	return FALSE;
}

boolean extraction_transport_can_board(long unit_index, long vehicle_index, short seat_index)
{
	struct unit_datum *unit, *vehicle;
	struct player_datum *player;
	struct extraction_run const *run;
	long slot;
	short faction;
	if (!extraction_requested() || !extraction.bound || !extraction.admitted) return TRUE;
	for (faction = 0; faction < 2; faction++)
		if (extraction.dropship_names[faction] != NONE &&
			object_index_from_name_index(extraction.dropship_names[faction]) == vehicle_index) break;
	if (faction == 2) return TRUE; /* No restrictions on ordinary native vehicles. */
	unit = (struct unit_datum *)object_try_and_get_and_verify_type(unit_index, _object_mask_unit);
	if (!unit) return FALSE;
	if (unit->unit.player_index == NONE) return TRUE; /* Authored NPC crews. */
	player = player_try_and_get(unit->unit.player_index);
	vehicle = (struct unit_datum *)object_try_and_get_and_verify_type(vehicle_index, _object_mask_vehicle);
	if (!player || player->unit_index != unit_index || player->quit_out_of_game ||
		!vehicle || TEST_FLAG(vehicle->object.damage_flags, _object_dead_bit) || extraction_unit_pending_death(vehicle) ||
		!(vehicle->object.body_vitality > 0.0f) || TEST_FLAG(unit->object.damage_flags, _object_dead_bit) ||
		extraction_unit_pending_death(unit) || extraction_medical_incapacitated(unit_index) ||
		extraction_faction(unit->object.owner_team_index) != faction ||
		extraction_faction((short)player->team_index) != faction) return FALSE;
	/* Crew-only maps still use their authored touchdown rules. Native
	 * playback must release the aircraft before accepting new passengers. */
	if ((extraction.dropship_landing_groups[faction] != NONE || extraction.dropship_boarding_groups[faction] != NONE) &&
		!extraction_transport_arrival_ready(faction, vehicle_index) &&
		!extraction_transport_completed_return(faction, vehicle_index)) return FALSE;
	if (extraction.dropship_boarding_groups[faction] == NONE) return TRUE;
	if (!extraction_transport_seat_allowed(vehicle, seat_index, TRUE)) return FALSE;

	/* Ships with a crew-readiness signal reserve their seats for runs that
	 * can actually depart. Ordinary Halo seating still owns distance,
	 * facing, animation and occupied-seat checks. */
	slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(unit->unit.player_index);
	if (extraction.suspended || cinematic_in_progress() || !VALID_INDEX(slot, NUMBEROF(extraction_runs))) return FALSE;
	run = &extraction_runs[slot];
	if (run->player != unit->unit.player_index || !extraction_call_owner_current(run, player)) return FALSE;
	if (extraction_transport_at_return(faction, vehicle_index))
		return run->phase == _extraction_deployed && (!extraction.pools.fares[faction] ||
			(!run->field_reached && extraction_ride_ticket(run, faction, vehicle_index)));
	return run->phase == _extraction_ready && extraction_transport_at_field(faction, vehicle_index) &&
		extraction_squad_objectives_ready(run);
}

boolean extraction_transport_uses_hover_exit(struct unit_datum const *passenger)
{
	short faction;
	long ship = passenger->object.parent_object_index;
	if (passenger->unit.player_index == NONE || ship == NONE ||
		!extraction_requested() || !extraction.bound || !extraction.admitted) return FALSE;
	for (faction = 0; faction < NUMBEROF(extraction.dropship_names); faction++)
		if (extraction.dropship_names[faction] != NONE &&
			object_index_from_name_index(extraction.dropship_names[faction]) == ship)
			return ((extraction.dropship_hover_transfer[faction] && extraction_transport_at_field(faction, ship)) ||
				(extraction.dropship_hover_home[faction] && extraction_transport_at_return(faction, ship))) &&
				extraction_transport_hover_ready(ship);
	return FALSE;
}

boolean extraction_transport_can_disembark(struct unit_datum const *passenger)
{
	long ship = passenger->object.parent_object_index;
	short faction;
	if (passenger->unit.player_index == NONE || ship == NONE ||
		!extraction_requested() || !extraction.bound || !extraction.admitted) return TRUE;
	for (faction = 0; faction < 2; faction++)
		if (extraction.dropship_names[faction] != NONE &&
			(extraction.dropship_landing_groups[faction] != NONE || extraction.dropship_boarding_groups[faction] != NONE) &&
			object_index_from_name_index(extraction.dropship_names[faction]) == ship)
		{
			struct extraction_run const *run;
			long slot;
			struct unit_datum *vehicle = (struct unit_datum *)
				object_try_and_get_and_verify_type(ship, _object_mask_vehicle);
			/* A damaged or destroyed craft must still release its passengers. */
			if (!vehicle || TEST_FLAG(vehicle->object.damage_flags, _object_dead_bit) ||
				extraction_unit_pending_death(vehicle) || !(vehicle->object.body_vitality > 0.f) ||
				extraction_transport_arrival_ready(faction, ship) ||
				extraction_transport_completed_return(faction, ship)) return TRUE;

			/* A first insertion can settle on an uneven home pad after a rider
			 * boards. Let that rider step out through native seat exit while
			 * keeping the authored departure and return signals unchanged. */
			slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(passenger->unit.player_index);
			if (!VALID_INDEX(slot, NUMBEROF(extraction_runs))) return FALSE;
			run = &extraction_runs[slot];
			return run->player == passenger->unit.player_index && run->phase == _extraction_deployed &&
				!run->field_reached && extraction.dropship_boarding_groups[faction] != NONE &&
				!extraction.dropship_hover_home[faction] && extraction.dropship_completed[faction] != ship && !extraction.suspended &&
				!cinematic_in_progress() && !recorded_animation_has_thread(ship) && !vehicle_is_hovering(ship) &&
				TEST_FLAG(vehicle->object.flags, _object_on_ground_bit) &&
				TEST_FLAG(vehicle->object.flags, _object_at_rest_bit) && !vehicle_is_flipped(ship) &&
				extraction_transport_at_return(faction, ship);
		}
	return TRUE;
}

/* Action can run between native arrival and the host's occupied-return
 * check. Keep the seat until that check runs. A blocked transaction must
 * never trap a passenger, and forced exits still use the native rules. */
boolean extraction_transport_awaits_bank(long unit_index, struct unit_datum const *passenger)
{
	struct extraction_run const *run;
	long slot, ship;
	short faction;
	if (passenger->unit.player_index == NONE || !extraction.bound || !extraction.admitted ||
		extraction.suspended || network_game_distributed_client()) return FALSE;
	slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(passenger->unit.player_index);
	if (!VALID_INDEX(slot, NUMBEROF(extraction_runs))) return FALSE;
	run = &extraction_runs[slot];
	if (run->phase != _extraction_ready || run->ground_evacuation || run->blocked ||
		run->player != passenger->unit.player_index || run->unit != unit_index ||
		run->dropship == NONE || run->dropship_team != passenger->object.owner_team_index ||
		passenger->unit.grenade_throw_state != _unit_grenade_throw_idle ||
		extraction_medical_incapacitated(unit_index) || !extraction_squad_objectives_ready(run))
		return FALSE;
	ship = extraction_player_dropship(passenger);
	faction = extraction_faction(run->dropship_team);
	return ship == run->dropship && VALID_INDEX(faction, 2) &&
		extraction_transport_at_return(faction, ship) && extraction_transport_arrival_ready(faction, ship);
}

wchar_t const *extraction_transport_passenger_prompt(struct unit_datum const *passenger)
{
	struct extraction_run const *run;
	long slot, ship;
	if (passenger->object.parent_object_index == NONE || passenger->unit.player_index == NONE ||
		!extraction_owns_map())
		return NULL;
	ship = extraction_player_dropship(passenger);
	if (ship == NONE) return NULL;

	slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(passenger->unit.player_index);
	run = VALID_INDEX(slot, NUMBEROF(extraction_runs)) ? &extraction_runs[slot] : NULL;
	if (run && run->player == passenger->unit.player_index && run->dropship == ship &&
		(run->phase == _extraction_ready || run->phase == _extraction_settling) &&
		passenger->unit.animation.state != _unit_state_exiting_seat)
		return L"Stay aboard to bank your gear";

	if (passenger->unit.animation.state == _unit_state_exiting_seat)
		return NULL;
	if (!extraction_transport_can_disembark(passenger) ||
		unit_animation_busy(&passenger->unit.animation))
		return L"Stay seated until the exit opens";
	/* An unscheduled stop permits escape, but is not a mission arrival.
	 * Match the native regional landing signal even for guest prompts. */
	if (scenario_uses_regional_gameplay(global_scenario))
	{
		short faction = extraction_faction(passenger->object.owner_team_index);
		if (!extraction_transport_at_field(faction, ship) && !extraction_transport_at_return(faction, ship))
			return L"Off pad | %action to exit early";
	}
	if (extraction_transport_uses_hover_exit(passenger))
		return L"Press %action to deploy";
	return L"Press %action to disembark";
}

/* Consume an occupied arrival once, including an exit started between
 * simulation samples. A booking alone never changes the persistent wallet. */
static void extraction_ride_arrived(struct extraction_run *run, short faction, long ship)
{
	struct player_datum const *player;
	struct unit_datum const *passenger;
	unsigned long fare = run->booked_fare;
	char message[96];
	if (!fare || !run->ride_boarded || !extraction_ride_ticket(run, faction, ship)) return;
	player = player_try_and_get(run->player);
	if (!player || extraction_faction((short)player->team_index) != faction ||
		!extraction_call_owner_current(run, player) || extraction_medical_incapacitated(run->unit)) return;
	passenger = unit_try_and_get(run->unit);
	if (!passenger || passenger->unit.player_index != run->player || player->unit_index != run->unit ||
		!(passenger->object.body_vitality > 0.0f) || TEST_FLAG(passenger->object.damage_flags, _object_dead_bit) ||
		extraction_unit_pending_death(passenger) || extraction_player_dropship(passenger) != ship) return;
	/* Retry one unpublished debit only while the same rider is still aboard.
	 * A published, unconfirmed record uses the normal gear flush instead. */
	if (run->fare_retry && (unsigned long)game_time_get() - run->fare_failed_at < TICKS_PER_SECOND)
		return;
	if (!gear_spend_credits(&run->gear, fare))
	{
		if (!run->fare_retry && passenger->unit.animation.state != _unit_state_exiting_seat)
		{
			run->fare_retry = TRUE;
			run->fare_failed_at = (unsigned long)game_time_get();
			extraction_tell(run, "Fare save failed. Retrying once if still aboard.");
			return;
		}
		run->booked_fare = 0;
		run->ride_boarded = FALSE;
		extraction_tell(run, "Fare could not be saved. No charge.");
		return;
	}
	run->booked_fare = 0;
	run->ride_boarded = FALSE;
	snprintf(message, sizeof(message), run->gear.pending ?
		"ARRIVED | %s | %lu cr deducted. Balance %lu cr. Save pending." :
		"ARRIVED | %s | Paid %lu cr. Balance %lu cr.",
		extraction.pools.destinations[faction], fare, run->gear.record.credits);
	extraction_tell(run, message);
}

void extraction_transport_seat_transition_started(struct unit_datum const *passenger)
{
	long ship = passenger->object.parent_object_index;
	long slot;
	short faction;
	if (!extraction.bound || !extraction.admitted || network_game_distributed_client() ||
		passenger->unit.player_index == NONE || ship == NONE || passenger->unit.parent_seat_index == NONE) return;
	slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(passenger->unit.player_index);
	faction = extraction_faction(passenger->object.owner_team_index);
	if (!extraction.survival && VALID_INDEX(slot, NUMBEROF(extraction_runs)) && VALID_INDEX(faction, 2))
	{
		struct extraction_run *run = &extraction_runs[slot];
		if (run->player == passenger->unit.player_index && run->phase == _extraction_deployed &&
			!run->field_exit_notice_sent && extraction_player_dropship(passenger) == ship &&
			extraction_transport_at_field(faction, ship) && extraction_transport_arrival_ready(faction, ship))
		{
			extraction_ride_arrived(run, faction, ship);
			run->field_exit_notice_pending = TRUE;
		}
	}
	/* Invalidate the attached craft even if its rider or hull lost eligibility
	 * before a forced exit. HaloScript can read the group again this tick. */
	for (faction = 0; faction < NUMBEROF(extraction.dropship_names); faction++)
	{
		short group = extraction.dropship_boarding_groups[faction];
		short name = extraction.dropship_names[faction];
		if (group != NONE && name != NONE && object_index_from_name_index(name) == ship &&
			device_group_get_value(group) != 0.f) device_group_set_actual_value(group, 0.f);
	}
}

void extraction_transport_recording_started(long unit_index)
{
	short faction;
	if (!extraction.bound || !extraction.admitted || network_game_distributed_client()) return;
	for (faction = 0; faction < NUMBEROF(extraction.dropship_names); faction++)
	{
		short landing_group = extraction.dropship_landing_groups[faction];
		short boarding_group = extraction.dropship_boarding_groups[faction];
		if ((landing_group == NONE && boarding_group == NONE) || extraction.dropship_names[faction] == NONE ||
			object_index_from_name_index(extraction.dropship_names[faction]) != unit_index) continue;
		extraction.dropship_return_stop[faction] = FALSE;
		/* HaloScript can read these outputs again before the next tick. */
		if (landing_group != NONE && device_group_get_value(landing_group) != 0.f)
			device_group_set_actual_value(landing_group, 0.f);
		if (boarding_group != NONE && device_group_get_value(boarding_group) != 0.f)
			device_group_set_actual_value(boarding_group, 0.f);
	}
}

static boolean extraction_at_return(struct extraction_run const *run, long unit_index)
{
	struct unit_datum *unit = (struct unit_datum *)object_try_and_get_and_verify_type(unit_index, _object_mask_biped);
	if (!unit) return FALSE;
	/* The ship's authored return pad governs banking while aboard.
	 * On foot, paired bases each accept only their own faction. */
	if (run->dropship != NONE && extraction_player_dropship(unit) == run->dropship)
	{
		short faction = extraction_faction(unit->object.owner_team_index);
		if (faction != NONE && !extraction_transport_arrival_ready(faction, run->dropship)) return FALSE;
		return extraction_transport_at_return(faction, run->dropship);
	}
	if (extraction.separate_hubs)
	{
		short faction = extraction_faction(unit->object.owner_team_index);
		return VALID_INDEX(faction, 2) && extraction_in_faction_hub(faction, unit_index);
	}
	return extraction_at_hub(unit_index);
}

boolean extraction_transport_idle_at_pad(long vehicle_index)
{
	short faction;

	if (!extraction_owns_map() || extraction.suspended || recorded_animation_has_thread(vehicle_index) ||
		!vehicle_is_landed(vehicle_index)) return FALSE;
	for (faction = 0; faction < NUMBEROF(extraction.dropship_names); faction++)
		if (extraction.dropship_names[faction] != NONE && extraction.dropship_landing_groups[faction] != NONE &&
			object_index_from_name_index(extraction.dropship_names[faction]) == vehicle_index)
		{
			if (extraction_transport_at_field(faction, vehicle_index))
				return !extraction.dropship_hover_transfer[faction];
			/* The authored landing signal can open the cabin before physics
			 * sleeps. Keep lift off for the parked pilot across that change. */
			return !extraction.dropship_hover_home[faction] && extraction.dropship_return_zones[faction] != NONE &&
				extraction.dropship_boarding_groups[faction] != NONE &&
				extraction.dropship_call_groups[faction] != NONE &&
				scenario_uses_regional_gameplay(global_scenario) &&
				extraction_transport_at_return(faction, vehicle_index);
		}
	return FALSE;
}

boolean extraction_transport_brake_at_pad(long vehicle_index)
{
	short faction, index;

	if (!extraction_owns_map() || extraction.suspended || recorded_animation_has_thread(vehicle_index))
		return FALSE;
	for (faction = 0; faction < NUMBEROF(extraction.dropship_return_zones); faction++)
	{
		short zone = extraction.dropship_return_zones[faction];
		boolean native_touchdown = FALSE;
		if (zone == NONE)
			continue;
		/* Managed native routes lock the cabin on approach, including empty
		 * flights. The pilot still has to command a grounded touchdown
		 * before vehicle physics applies the brake. */
		if (extraction.dropship_landing_groups[faction] != NONE &&
			extraction.dropship_boarding_groups[faction] != NONE && extraction.dropship_call_groups[faction] != NONE &&
			extraction.dropship_names[faction] != NONE &&
			object_index_from_name_index(extraction.dropship_names[faction]) == vehicle_index &&
			scenario_uses_regional_gameplay(global_scenario))
		{
			struct unit_datum const *ship =
				object_try_and_get_and_verify_type(vehicle_index, _object_mask_vehicle);
			native_touchdown = ship && TEST_FLAG(ship->unit.flags, _unit_not_enterable_by_player_bit);
		}
		if (native_touchdown && !extraction.dropship_hover_transfer[faction] &&
			extraction_transport_at_field(faction, vehicle_index))
			return TRUE;
		if (extraction.dropship_hover_home[faction] ||
			(!native_touchdown && extraction.dropship_evacuating[faction] != vehicle_index) ||
			!extraction_transport_at_return(faction, vehicle_index))
			continue;
		if (native_touchdown)
			return TRUE;
		for (index = 0; index < NUMBEROF(extraction_runs); index++)
		{
			struct extraction_run const *run = &extraction_runs[index];
			/* A seated crew still needs the pad while a durable bank retries. */
			if ((run->phase == _extraction_ready || run->phase == _extraction_settling) &&
				run->dropship == vehicle_index)
			{
				struct unit_datum *unit = (struct unit_datum *)object_try_and_get_and_verify_type(run->unit, _object_mask_biped);
				if (unit && extraction_player_dropship(unit) == vehicle_index)
					return TRUE;
			}
		}
	}
	return FALSE;
}

static boolean extraction_return_ready(struct extraction_run *run, struct unit_datum const *unit)
{
	long dropship;
	if (run->ground_evacuation)
		return unit->object.parent_object_index == NONE && extraction_at_return(run, run->unit);
	if (extraction.dropship_names[0] == NONE && extraction.dropship_names[1] == NONE)
		return extraction_at_return(run, run->unit); /* existing hub-only maps */
	dropship = extraction_player_dropship(unit);
	if (dropship == NONE || (run->dropship != NONE &&
		(run->dropship != dropship || run->dropship_team != unit->object.owner_team_index)))
	{
		if (run->dropship != NONE)
			extraction_tell(run, "BOARDING CANCELLED | Return to your assigned dropship at the landing zone. Gear remains at risk.");
		run->dropship = NONE;
		return FALSE;
	}
	if (run->dropship == NONE)
	{
		short faction = extraction_faction(unit->object.owner_team_index);
		if (extraction_medical_incapacitated(run->unit) ||
			!extraction_transport_at_field(faction, dropship) ||
			!extraction_transport_arrival_ready(faction, dropship) ||
			(extraction.dropship_boarding_groups[faction] != NONE &&
				unit->unit.animation.state == _unit_state_entering_seat)) return FALSE;
		run->dropship = dropship;
		run->dropship_team = unit->object.owner_team_index;
		extraction.dropship_evacuating[faction] = dropship;
		extraction.dropship_return_stop[faction] = FALSE;
		extraction.dropship_banked[faction] = extraction.dropship_completed[faction] = NONE;
		extraction_tell(run, "BOARDED | Stay aboard until GEAR BANKED appears at HQ. No deposit needed.");
		return FALSE;
	}
	/* The authored native pilot/flight and camera scripts own departure. Do
	 * not bank a timer, a walk into the hub, a new ship reusing a slot, or a
	 * passenger who left the transport. Keep it alive at the hub until the
	 * cinematic ends and the existing settlement callback releases it. */
	return !cinematic_in_progress() && extraction_at_return(run, run->unit);
}

static void extraction_finish_return(struct extraction_run *run)
{
	struct unit_datum const *unit;
	char text[128];
	char const *banked = run->gear.session_only ? "SESSION GEAR BANKED" : "GEAR BANKED";
	char const *exit_hint = "";
	short faction;
	run->retry_tick = game_time_get();
	extraction_report_stage(run, _gear_escaped);
	if (!gear_finish_escape(&run->gear))
	{
		extraction_block(run, "RECOVERY PENDING | Escaped gear secured in escrow; banking will retry."); return;
	}
	if (run->report.staged && run->report.outcome == _gear_escaped &&
		!memcmp(run->report.run, run->gear.run, GEAR_ID_BYTES))
	{
		/* Snapshot the actual award after durable settlement, including credit caps and save retries. */
		run->report.paid = run->gear.record.credits - run->report.balance_before;
		run->report.ready = TRUE;
	}
	extraction_remember_bank(run);
	run->phase = _extraction_returned; run->blocked = FALSE;
	unit = object_try_and_get_and_verify_type(run->unit, _object_mask_biped);
	faction = unit ? extraction_faction(unit->object.owner_team_index) : NONE;
	if (run->dropship != NONE && unit && extraction_player_dropship(unit) == run->dropship &&
		extraction_transport_can_disembark(unit))
		exit_hint = " Use your seat exit to disembark at the hub.";
	if (run->report.ready && run->report.mission)
		snprintf(text, sizeof(text), "MISSION COMPLETE | %s | +%lu cr.%s", banked, run->report.paid, exit_hint);
	else if (extraction_has_debrief(faction))
		snprintf(text, sizeof(text), "%s | Debrief available at the hub.%s", banked, exit_hint);
	else
		snprintf(text, sizeof(text), "%s | Stash %d/%d | Frag %d Plasma %d.%s", banked,
			(int)run->gear.record.count, GEAR_CAPACITY, (int)run->gear.record.grenades[0], (int)run->gear.record.grenades[1], exit_hint);
	extraction_tell(run, text);
}

static void extraction_update_run(struct extraction_run *run, struct player_datum const *player, long now)
{
	struct unit_datum *unit;
	boolean return_ready = FALSE;
	boolean objectives_ready;
	byte owner[GEAR_ID_BYTES];
	if (run->discard_deadline)
	{
		unit = (struct unit_datum *)object_try_and_get_and_verify_type(player->unit_index, _object_mask_biped);
		if (now > run->discard_deadline || !unit || player->unit_index != run->discard_unit ||
			TEST_FLAG(unit->object.damage_flags, _object_dead_bit) || extraction_unit_pending_death(unit) || unit->object.parent_object_index != NONE ||
			extraction_medical_incapacitated(player->unit_index) || cinematic_in_progress() ||
			!extraction_at_hub(player->unit_index) ||
			extraction_resolve_owner(player, run->player, owner) || memcmp(owner, run->owner, GEAR_ID_BYTES))
			run->discard_deadline = 0;
	}
	if (run->phase == _extraction_settling || run->phase == _extraction_losing || run->phase == _extraction_cancelling)
	{
		if ((unsigned long)now - (unsigned long)run->retry_tick < TICKS_PER_SECOND) return;
		/* A retry can outlive the account binding without a terminal visit.
		 * Finish against the original durable record as on disconnect,
		 * without publishing its report to the replacement player. */
		if (run->gear.opened && !run->gear.session_only &&
			(extraction_resolve_owner(player, run->player, owner) || memcmp(owner, run->owner, GEAR_ID_BYTES)))
		{
			long lost_body = run->phase == _extraction_losing ? run->unit : NONE;
			extraction_detach_owner(run);
			/* Closing the old profile must not turn a delayed loss into
			 * a fresh spawn for the new account. */
			if (lost_body != NONE)
			{
				run->unit = lost_body;
				run->phase = _extraction_lost;
			}
			return;
		}
		run->retry_tick = now;
		if (run->phase == _extraction_settling) extraction_finish_return(run);
		else if (run->phase == _extraction_losing) extraction_lose_run(run);
		else
		{
			boolean refunded = gear_cancel_reservation(&run->gear);
			if (run->restore_pose)
			{
				/* Never move a replacement body or a vehicle on a delayed refund. */
				unit = (struct unit_datum *)object_try_and_get_and_verify_type(run->restore_unit, _object_mask_biped);
				if (player->unit_index == run->restore_unit && unit && unit->unit.player_index == run->player &&
					!TEST_FLAG(unit->object.damage_flags, _object_dead_bit) && !extraction_unit_pending_death(unit))
				{
					if (unit->object.parent_object_index != NONE ||
						!players_extraction_deployment_move(run->player, run->restore_bsp, &run->restore_position,
							&run->restore_forward, &run->restore_up))
						return;
					/* The failed insertion may have received input while waiting. */
					players_extraction_deployment_commit(run->player, &run->restore_forward);
				}
				run->restore_pose = FALSE;
			}
			if (!refunded) return;
			run->phase = _extraction_hub; run->blocked = FALSE;
			extraction_tell(run, "LOADOUT RETURNED | Retry deployment when ready.");
		}
		return;
	}
	if ((run->phase == _extraction_returned || run->phase == _extraction_lost) &&
		run->report.ready && !run->report.announced && !run->gear.pending &&
		!cinematic_in_progress() && !extraction_resolve_owner(player, run->player, owner) && !memcmp(owner, run->owner, GEAR_ID_BYTES))
	{
		unit = (struct unit_datum *)object_try_and_get_and_verify_type(player->unit_index, _object_mask_biped);
		if (unit && unit->unit.player_index == run->player && unit->object.parent_object_index == NONE &&
			!TEST_FLAG(unit->object.damage_flags, _object_dead_bit) && !extraction_unit_pending_death(unit) &&
			!extraction_medical_incapacitated(player->unit_index) && extraction_at_return(run, player->unit_index))
		{
			short faction = extraction_faction(unit->object.owner_team_index);
			if (extraction_has_debrief(faction)) extraction_debrief(run);
			else if (extraction_has_regional_gear_report(faction))
			{
				run->report.announced = TRUE;
				extraction_tell(run, run->report.mission ?
					"MISSION COMPLETE | Gear banked. Use the HQ terminal for your report. Deploy starts a new run." :
					"REPORT READY | Open your run report at the gear bank.");
			}
		}
	}
	if (run->phase != _extraction_deployed && run->phase != _extraction_activating && run->phase != _extraction_ready) return;
	unit = (struct unit_datum *)object_try_and_get_and_verify_type(run->unit, _object_mask_biped);
	if (player->unit_index != run->unit || player->local_player_index != run->local_player || !unit ||
		unit->unit.player_index != run->player || TEST_FLAG(unit->object.damage_flags, _object_dead_bit) ||
		extraction_resolve_owner(player, run->player, owner) || memcmp(owner, run->owner, GEAR_ID_BYTES))
	{
		extraction_lose_run(run); return;
	}
	if (extraction_unit_pending_death(unit)) return; /* Native death decides the loss next tick. */
	/* The equipment has already been issued. Retry the published confirmation
	 * for this owner without reissuing gear or restarting the operation. */
	if (run->phase == _extraction_deployed && run->gear.pending && run->gear.record.phase == _gear_deployed)
	{
		if ((unsigned long)now - (unsigned long)run->retry_tick >= TICKS_PER_SECOND)
		{
			run->retry_tick = now;
			gear_confirm_deployment(&run->gear);
		}
		if (run->gear.pending) return;
	}
	if (run->phase == _extraction_ready) return_ready = extraction_return_ready(run, unit);
	if (extraction_medical_incapacitated(run->unit))
	{
		if (run->phase == _extraction_activating)
		{
			run->phase = _extraction_deployed; run->activation_ticks = 0;
		}
		return; /* Retain owned gear while alive; an incapacitated body cannot escape. */
	}
	objectives_ready = extraction_squad_objectives_ready(run);
	if (VALID_INDEX(run->squad, NUMBEROF(extraction.squads)) &&
		extraction.squads[run->squad].ready_group != NONE)
	{
		if (objectives_ready && !run->objectives_announced)
		{
			short faction = extraction_faction((short)player->team_index);
			if (VALID_INDEX(faction, 2) && extraction_air_call_waypoint(faction, run->unit) != NONE)
				extraction_tell(run, "OBJECTIVES COMPLETE | Go to the aircraft pickup marker. Press Action with no object selected.");
			else if (VALID_INDEX(faction, 2) && extraction.field_use_ground[faction])
				extraction_tell(run, "OBJECTIVES COMPLETE | At the ground evacuation zone, press Action with no object selected.");
			else
				extraction_tell(run, "OBJECTIVES COMPLETE | Use the Evacuation Call control at your landing zone.");
		}
		run->objectives_announced = objectives_ready;
	}
	if (run->phase == _extraction_deployed)
	{
		short faction = extraction_faction(unit->object.owner_team_index);
		long ship = extraction_player_dropship(unit);
		boolean at_field = ship != NONE && extraction_transport_at_field(faction, ship) &&
			extraction_transport_arrival_ready(faction, ship);
		boolean exiting = unit->unit.animation.state == _unit_state_exiting_seat;
		boolean exit_ready = at_field && unit->unit.parent_seat_index != NONE &&
			!exiting && !unit_animation_busy(&unit->unit.animation);

		if (run->booked_fare)
		{
			if (ship != NONE && extraction_ride_ticket(run, faction, ship))
			{
				if (!at_field && extraction_transport_at_return(faction, ship) &&
					unit->unit.animation.state != _unit_state_entering_seat && !exiting)
					run->ride_boarded = TRUE;
				if (at_field) extraction_ride_arrived(run, faction, ship);
			}
			else if (run->ride_boarded || faction != run->booked_faction ||
				!extraction_ride_offered(run, player) ||
				object_index_from_name_index(extraction.dropship_names[faction]) != run->booked_ship ||
				!extraction_transport_at_return(faction, run->booked_ship))
			{
				run->booked_fare = 0;
				run->ride_boarded = FALSE;
				extraction_tell(run, "Passenger booking released. No charge.");
			}
		}
		/* A deployed player may travel overland instead of taking the
		 * insertion flight. Only a faction-owned field volume in this BSP
		 * proves arrival. Walking around HQ to board is not a departure.
		 * This releases the insertion crew wait, never the evacuation gate. */
		if (at_field || (!run->field_reached && extraction.separate_hubs &&
			!run->booked_fare && unit->object.parent_object_index == NONE &&
			VALID_INDEX(faction, 2) && extraction_faction((short)player->team_index) == faction &&
			(extraction_at_ground_zone(faction, run->unit) || extraction_at_call_zone(faction, run->unit))))
			run->field_reached = TRUE;
		/* Pavement contact can briefly enter and leave the native exit gate.
		 * Delay the durable notice, leaving native egress and its live prompt immediate. */
		if (!exit_ready)
			run->field_exit_stable_ticks = 0;
		else if (run->field_exit_stable_ticks < EXTRACTION_EXIT_NOTICE_STABLE_TICKS)
			run->field_exit_stable_ticks++;
		exit_ready = run->field_exit_stable_ticks == EXTRACTION_EXIT_NOTICE_STABLE_TICKS;
		if (exit_ready && !run->field_exit_ready && !extraction.survival)
			extraction_tell(run, extraction.dropship_hover_transfer[faction]
				? "AT TRANSFER | Press Action to exit and deploy."
				: "LANDED | Press Action to disembark.");
		else if (!exit_ready && run->field_exit_ready && ship != NONE && !exiting && !extraction.survival &&
			(!extraction_transport_can_disembark(unit) || (at_field && unit_animation_busy(&unit->unit.animation))))
			extraction_tell(run, "WAIT TO DISEMBARK | Stay seated until the exit opens.");
		/* The transition hook runs before detach. Wait for actual on-foot control. */
		if (run->field_exit_notice_pending && unit->object.parent_object_index == NONE)
		{
			run->field_exit_notice_pending = FALSE;
			run->field_exit_notice_sent = TRUE;
			run->field_reached = TRUE;
			extraction_tell(run, extraction_field_objective(run));
			extraction_tell(run, "FIELD KIT | Hold Reload or Light and press Action with no object selected.");
		}
		/* Revoke a published notice immediately when the native gate closes. */
		run->field_exit_ready = exit_ready;
	}
	if ((run->phase == _extraction_activating || run->phase == _extraction_ready) && !objectives_ready)
	{
		run->phase = _extraction_deployed; run->activation_ticks = 0; run->dropship = NONE;
		extraction_tell(run, "EXTRACTION CANCELLED | Your squad's authored objectives are no longer complete.");
	}
	if (run->phase == _extraction_activating)
	{
		short faction = extraction_faction(unit->object.owner_team_index);
		boolean present = run->ground_evacuation ? unit->object.parent_object_index == NONE &&
			extraction_at_ground_zone(faction, run->unit) : extraction_at_call_zone(faction, run->unit);
		if (!present)
		{
			run->phase = _extraction_deployed; run->activation_ticks = 0;
			extraction_tell(run, "ACTIVATION CANCELLED | Return and use the extraction control to retry.");
		}
		else if (--run->activation_ticks <= 0)
		{
			run->phase = _extraction_ready;
			extraction_tell(run, run->ground_evacuation ?
				"GROUND EVACUATION READY | Reach HQ on foot or dismount there. Gear banks automatically." :
				!VALID_INDEX(faction, 2) || extraction.dropship_names[faction] == NONE ?
				"EXTRACTION SIGNAL READY | Reach the return point alive." :
				!extraction_field_route(run, player, TRUE, NULL) ?
				"EVAC SIGNAL READY | Stand clear until boarding. Field Kit offers ground evacuation." :
				extraction.dropship_hover_transfer[faction] ?
				"EVAC SIGNAL READY | Stand clear until the dropship hovers. Board when prompted." :
				"EVAC SIGNAL READY | Stand clear of the landing pad. Board when prompted.");
			return_ready = extraction_return_ready(run, unit);
		}
	}
	if (run->phase == _extraction_ready &&
		((extraction.survival && coop_enemies_firefight_outcome() == 1) ||
		 ((!extraction.survival || extraction.evacuation) && return_ready)) &&
		unit->unit.grenade_throw_state == _unit_grenade_throw_idle)
	{
		struct game_modes_inventory equipment;
		long objects[GAME_MODES_INVENTORY_WEAPONS];
		enum gear_escape_reward reward = _gear_reward_none;
		if (run->blocked && (unsigned long)now - (unsigned long)run->retry_tick < TICKS_PER_SECOND) return;
		run->retry_tick = now;
		if (!game_modes_inventory_capture(run->player, &equipment))
		{
			extraction_block(run, "RETURN BLOCKED | Native equipment is unavailable; no recovery committed."); return;
		}
		if (run->gear.record.count + equipment.weapon_count > GEAR_CAPACITY)
		{
			extraction_block(run, "STASH FULL | Drop unwanted weapons before returning, or make room on the next deployment."); return;
		}
		memcpy(objects, unit->unit.weapon_object_indices, sizeof(objects));
		if (!extraction.survival)
		{
			reward = _gear_reward_extraction;
			if (VALID_INDEX(run->squad, NUMBEROF(extraction.squads)) &&
				extraction.squads[run->squad].ready_group != NONE && objectives_ready)
				reward = _gear_reward_objectives;
		}
		gear_prepare_escape_with_powerups(&run->gear, &equipment, objects,
			extraction_carried_powerups(run, run->unit, FALSE), extraction_carried_powerups(run, run->unit, TRUE), reward);
		if (run->gear.record.phase != _gear_escrow)
		{
			extraction_block(run, "RETURN PENDING | Stash write failed; keep your gear and retry here."); return;
		}
		/* One game-thread operation: no simulation/input runs between the
		 * captured escrow and consuming these exact authoritative objects. */
		if (!game_modes_inventory_consume(run->player, &equipment, objects))
		{
			extraction.suspended = TRUE;
			extraction_notice("Recovery stopped: native equipment changed during settlement. Restart this map fresh."); return;
		}
		run->overshields = run->camouflage = 0;
		run->phase = _extraction_settling; run->blocked = FALSE;
		extraction_finish_return(run);
	}
}

static boolean extraction_transport_crew_ready(short faction, long ship)
{
	short index, passengers = 0;
	unsigned long crew_squads = 0;
	boolean at_hub, at_lz, legacy_crew = FALSE;
	/* Boarding-only maps retain their authored landing rules. During recorded
	 * flight the playback thread owns departure readiness until cleanup. */
	if (cinematic_in_progress() || recorded_animation_has_thread(ship) ||
		!object_try_and_get_and_verify_type(ship, _object_mask_vehicle)) return FALSE;
	at_hub = extraction_transport_at_return(faction, ship);
	at_lz = extraction_transport_at_field(faction, ship);
	if (at_hub == at_lz) return FALSE;
	/* Actual passengers identify participating squads without another flight
	 * registry. Unboarded independent operations cannot veto this departure.
	 * Unsquadded maps retain the existing whole-faction wait. */
	for (index = 0; index < NUMBEROF(extraction_runs); index++)
	{
		struct extraction_run const *run = &extraction_runs[index];
		struct player_datum *player = player_try_and_get(run->player);
		struct unit_datum *unit;
		if (!player || player->quit_out_of_game) continue;
		unit = (struct unit_datum *)object_try_and_get_and_verify_type(player->unit_index, _object_mask_biped);
		if (!unit || unit->object.parent_object_index != ship) continue;
		/* A previous or newly ineligible passenger must physically disembark
		 * before this hull can carry a new crew out of the pad. */
		if (run->phase != (at_lz ? _extraction_ready : _extraction_deployed)) return FALSE;
		if (at_hub && extraction.pools.fares[faction] &&
			(!run->ride_boarded || !extraction_ride_ticket(run, faction, ship))) return FALSE;
		/* Preserve the native seat-admission requirements until departure.
		 * A still-attached rider with stale ownership cannot release a crew. */
		if (extraction_player_dropship(unit) != ship || extraction_faction((short)player->team_index) != faction ||
			unit->unit.player_index != run->player || !extraction_call_owner_current(run, player) ||
			(at_lz && !extraction_squad_objectives_ready(run)) ||
			TEST_FLAG(unit->object.damage_flags, _object_dead_bit) || extraction_unit_pending_death(unit) ||
			unit->unit.animation.state == _unit_state_entering_seat ||
			unit->unit.animation.state == _unit_state_exiting_seat ||
			extraction_medical_incapacitated(player->unit_index)) return FALSE;
		if (run->squad == NONE) legacy_crew = TRUE;
		else
		{
			if (!VALID_INDEX(run->squad, NUMBEROF(extraction.squads)) || extraction.squads[run->squad].name == NONE ||
				!run->squad_operation || run->squad_operation != extraction.squads[run->squad].operation) return FALSE;
			crew_squads |= FLAG(run->squad);
		}
	}
	for (index = 0; index < NUMBEROF(extraction_runs); index++)
	{
		struct extraction_run const *run = &extraction_runs[index];
		struct player_datum *player = player_try_and_get(run->player);
		struct unit_datum *unit;
		if (!player || player->quit_out_of_game) continue;
		if (run->dropship == ship && (run->phase == _extraction_settling || run->phase == _extraction_losing)) return FALSE;
		unit = (struct unit_datum *)object_try_and_get_and_verify_type(player->unit_index, _object_mask_biped);
		if (!unit || extraction_faction(unit->object.owner_team_index) != faction) continue;
		if (!legacy_crew && (!VALID_INDEX(run->squad, NUMBEROF(extraction.squads)) || !(crew_squads & FLAG(run->squad)) ||
			run->squad_operation != extraction.squads[run->squad].operation)) continue;
		if (at_lz && run->phase == _extraction_activating) return FALSE;
		/* Only booked squad members participate in a paid departure. */
		if (at_hub && extraction.pools.fares[faction] && !extraction_ride_ticket(run, faction, ship)) continue;
		/* A deployed teammate may approach a seat outside the hub volume.
		 * Only actual field arrival releases a run from the insertion crew. */
		if (at_lz ? run->phase != _extraction_ready :
			(run->phase != _extraction_deployed ||
				(run->field_reached && unit->object.parent_object_index != ship))) continue;
		passengers++;
		if (run->unit != player->unit_index || unit->unit.player_index != run->player ||
			TEST_FLAG(unit->object.damage_flags, _object_dead_bit) || extraction_unit_pending_death(unit) ||
			extraction_medical_incapacitated(player->unit_index) || extraction_player_dropship(unit) != ship ||
			(at_lz && run->dropship != ship)) return FALSE;
	}
	return passengers > 0;
}

static boolean extraction_transport_called(short faction)
{
	short index, zone = extraction_zone_for_faction(faction);
	if (extraction.suspended || extraction.dropship_names[faction] == NONE || zone == NONE) return FALSE;
	/* The shared activation control's position is not a faction request. Derive
	 * requests from current host-owned runs; a stale switch cannot call a ship
	 * for the other faction or survive death, cancellation or settlement. */
	for (index = 0; index < NUMBEROF(extraction_runs); index++)
	{
		struct extraction_run const *run = &extraction_runs[index];
		struct player_datum *player;
		struct unit_datum *unit;
		if (run->ground_evacuation || (run->phase != _extraction_activating && run->phase != _extraction_ready) ||
			run->gear.pending) continue;
		player = player_try_and_get(run->player);
		if (!player || player->quit_out_of_game || player->unit_index != run->unit ||
			extraction_faction((short)player->team_index) != faction) continue;
		unit = (struct unit_datum *)object_try_and_get_and_verify_type(run->unit, _object_mask_biped);
		if (!unit || unit->unit.player_index != run->player || extraction_faction(unit->object.owner_team_index) != faction ||
			TEST_FLAG(unit->object.damage_flags, _object_dead_bit) || extraction_unit_pending_death(unit)) continue;
		if (extraction_medical_incapacitated(run->unit)) continue;
		/* A completed managed pickup stays open while living callers approach.
		 * Countdown presence and actual boarding still use the field volume. */
		if (!extraction.survival && extraction.dropship_boarding_groups[faction] != NONE &&
			run->phase == _extraction_ready && run->dropship == NONE &&
			extraction_player_dropship(unit) == NONE && extraction_squad_objectives_ready(run)) return TRUE;
		if (unit->object.parent_object_index == NONE ? extraction_at_call_zone(faction, run->unit) :
			(extraction_player_dropship(unit) == run->dropship && run->dropship != NONE &&
				extraction_at_call_zone(faction, run->dropship))) return TRUE;
	}
	return FALSE;
}

static void extraction_transport_readiness(void)
{
	short faction;
	for (faction = 0; faction < 2; faction++)
	{
		short landing_group = extraction.dropship_landing_groups[faction];
		short boarding_group = extraction.dropship_boarding_groups[faction];
		if (landing_group != NONE || boarding_group != NONE)
		{
			long ship = extraction.suspended ? NONE : object_index_from_name_index(extraction.dropship_names[faction]);
			real landed, ready;
			if (extraction.dropship_return_stop[faction])
			{
				struct object_datum const *vehicle = object_try_and_get_and_verify_type(ship, _object_mask_vehicle);
				if (!vehicle || ship != extraction.dropship_completed[faction] ||
					!TEST_FLAG(vehicle->object.flags, _object_on_ground_bit) || recorded_animation_has_thread(ship) ||
					!extraction_transport_at_return(faction, ship))
					extraction.dropship_return_stop[faction] = FALSE;
			}
			landed = landing_group != NONE && ship != NONE &&
				extraction_transport_landing_signal(faction, ship) ? 1.f : 0.f;
			ready = boarding_group != NONE && ship != NONE && (landing_group == NONE || landed > 0.f) &&
				extraction_transport_crew_ready(faction, ship) ? 1.f : 0.f;
			if (landing_group != NONE && device_group_get_value(landing_group) != landed)
				device_group_set_actual_value(landing_group, landed);
			if (boarding_group != NONE && device_group_get_value(boarding_group) != ready)
				device_group_set_actual_value(boarding_group, ready);
		}
		if (extraction.dropship_call_groups[faction] != NONE)
		{
			real called = extraction_transport_called(faction) ? 1.f : 0.f;
			if (device_group_get_value(extraction.dropship_call_groups[faction]) != called)
				device_group_set_actual_value(extraction.dropship_call_groups[faction], called);
		}
	}
}

static void extraction_transport_completions(void)
{
	short faction, index;
	for (faction = 0; faction < 2; faction++)
	{
		struct unit_datum const *vehicle;
		long ship;
		boolean pending = FALSE;
		if (extraction.dropship_names[faction] == NONE) continue;
		ship = object_index_from_name_index(extraction.dropship_names[faction]);
		if (ship == NONE || ship != extraction.dropship_evacuating[faction] || ship == extraction.dropship_completed[faction]) continue;
		vehicle = (struct unit_datum const *)object_try_and_get_and_verify_type(ship, _object_mask_vehicle);
		if (!vehicle || TEST_FLAG(vehicle->object.damage_flags, _object_dead_bit) ||
			extraction_unit_pending_death(vehicle) || !(vehicle->object.body_vitality > 0.0f) ||
			!extraction_transport_at_return(faction, ship) || cinematic_in_progress() ||
			!extraction_transport_arrival_ready(faction, ship)) continue;
		/* The durable bank belongs to the arrival even if its owner leaves.
		 * Other squads and craft do not delay release. A connected boarded
		 * crewmate still settling keeps this aircraft at the hub. */
		for (index = 0; index < NUMBEROF(extraction_runs); index++)
		{
			struct extraction_run const *run = &extraction_runs[index];
			struct player_datum *player;
			if (run->dropship != ship) continue;
			player = player_try_and_get(run->player);
			if (!player || player->quit_out_of_game) continue;
			if (run->phase == _extraction_ready || run->phase == _extraction_settling ||
				run->phase == _extraction_losing) { pending = TRUE; break; }
		}
		if (pending) continue;
		extraction.dropship_completed[faction] = ship;
		if (ship == extraction.dropship_banked[faction])
		{
			extraction.dropship_return_stop[faction] = !extraction.dropship_hover_home[faction] &&
				extraction.dropship_return_zones[faction] != NONE && extraction.dropship_landing_groups[faction] != NONE;
			if (extraction_wake_mission_script(faction ? "forerunner_spirit_complete" : "forerunner_pelican_complete", TRUE))
				platform_log("extraction: %s crew banked; authored transport completion woken", faction ? "Spirit" : "Pelican");
		}
		else if (extraction_wake_mission_script(faction ? "forerunner_spirit_aborted" : "forerunner_pelican_aborted", TRUE))
			platform_log("extraction: %s evacuation aborted; authored transport release woken", faction ? "Spirit" : "Pelican");
	}
}

/* Wait for the faction's live spawn so a late joiner sees the host's
 * instructions at their own hub, after the match-level notice has passed. */
static long extraction_hub_console(short faction, long unit)
{
	short name = extraction.faction_names[faction];
	long terminal = name != NONE ? object_index_from_name_index(name) : NONE;
	struct control_datum const *control = control_try_and_get(terminal);

	if (!control || control->object.name_index != extraction.faction_names[faction] ||
		TEST_FLAG(control->object.flags, _object_outside_of_map_bit) ||
		object_get_regional_bsp(terminal) != object_get_regional_bsp(unit)) return NONE;
	return terminal;
}

/* An opted-in faction places new starts in protected staging within the
 * native HQ. Its separate arrival craft drops players outside staging. */
static boolean extraction_hub_arrival_pending(short faction, long unit_index, struct unit_datum const *unit)
{
	short staging = extraction.faction_arrival_staging[faction];

	return unit->object.parent_object_index != NONE ||
		(staging != NONE && (!TEST_FLAG(unit->object.flags, _object_on_ground_bit) ||
			!extraction_in_faction_hub(faction, unit_index) ||
			scenario_trigger_volume_test_object(staging, unit_index)));
}

static void extraction_brief_regional_player(struct extraction_run *run, struct player_datum const *player)
{
	struct unit_datum const *unit;
	short faction;

	if (run->hub_briefed || run->phase != _extraction_hub || cinematic_in_progress()) return;
	faction = extraction_faction((short)player->team_index);
	if (faction == NONE) return;
	unit = (struct unit_datum const *)object_try_and_get_and_verify_type(player->unit_index, _object_mask_unit);
	if (!unit || unit->unit.player_index != run->player || TEST_FLAG(unit->object.damage_flags, _object_dead_bit) ||
		!(unit->object.body_vitality > 0.0f) || extraction_unit_pending_death(unit) ||
		extraction_medical_incapacitated(player->unit_index) ||
		!extraction_in_faction_hub(faction, player->unit_index) ||
		extraction_hub_arrival_pending(faction, player->unit_index, unit)) return;

	if (extraction_hub_console(faction, player->unit_index) != NONE && extraction.guidance_arrow != NONE)
		extraction_tell(run, faction == 0 ? "UNSC HQ | Follow the marker to the wall terminal. Press Action." :
			"COVENANT HQ | Follow the marker to the wall terminal. Press Action.");
	else if (extraction.ground_calls[faction] != NONE && extraction.dropship_boarding_groups[faction] == NONE)
		extraction_tell(run, "HQ | Use Deploy to equip and leave by ground.");
	else
		extraction_tell(run, faction == 0 ? "UNSC | Use Deploy, then board the Pelican." :
			"Covenant | Use Deploy, then board the Spirit.");
	run->hub_briefed = TRUE;
}

static short extraction_guidance_next(struct extraction_run *run, short faction,
	enum extraction_guidance_route route, real_point3d const *position, short destination)
{
	short const *flags = extraction.guidance_routes[faction][route];
	byte count = extraction.guidance_route_counts[faction][route];
	byte *next = &run->guidance_route_next[route];
	byte index;

	/* Accept a later point if a player reaches it by a different approach. */
	for (index = *next; index < count; index++)
	{
		struct scenario_cutscene_flag const *flag =
			TAG_BLOCK_GET_ELEMENT(&global_scenario->cutscene_flags, flags[index], struct scenario_cutscene_flag);
		if (distance3d(position, &flag->position) <= EXTRACTION_GUIDANCE_ROUTE_REACH)
			*next = index + 1;
	}
	return *next < count ? flags[*next] : destination;
}

static void extraction_update_guidance(struct extraction_run *run, struct player_datum const *player)
{
	short faction, flag = NONE;
	long unit_index = player->unit_index, target = NONE;
	struct unit_datum const *unit;

	if (extraction.guidance_arrow == NONE) return;
	faction = extraction_faction((short)player->team_index);
	unit = object_try_and_get_and_verify_type(unit_index, _object_mask_biped);
	if (VALID_INDEX(faction, 2) && unit && unit->unit.player_index == run->player &&
		extraction_faction(unit->object.owner_team_index) == faction &&
		!TEST_FLAG(unit->object.damage_flags, _object_dead_bit) && !extraction_unit_pending_death(unit))
	{
		short const *route = extraction.guidance_flags[faction];

		switch (run->phase)
		{
		case _extraction_hub:
		case _extraction_lost:
		case _extraction_returned:
			if (run->phase == _extraction_hub && !run->hub_briefed &&
				extraction_hub_arrival_pending(faction, unit_index, unit)) break;
			if (extraction.separate_hubs && extraction_in_faction_hub(faction, unit_index))
			{
				target = extraction_hub_console(faction, unit_index);
				if (target != NONE)
				{
					if (player->action_result == _player_action_result_touch_device &&
						player->action_object_index == target) target = NONE;
					break;
				}
			}
			flag = run->phase == _extraction_returned && run->report.ready && run->report.mission &&
				!run->report.presented && route[_extraction_guidance_bank] != NONE ?
				route[_extraction_guidance_bank] : route[_extraction_guidance_deploy];
			break;
		case _extraction_deployed:
		{
			boolean objectives_ready = extraction_squad_objectives_ready(run);
			/* Keep the boarding prompt while players walk to the aircraft.
			 * Field guidance starts after arrival and disembarkation. */
			if (extraction.dropship_boarding_groups[faction] != NONE &&
				extraction.dropship_names[faction] != NONE &&
				(!extraction.pools.fares[faction] || run->booked_fare || unit->object.parent_object_index != NONE) &&
				(!run->field_reached || (unit->object.parent_object_index != NONE &&
				 unit->object.parent_object_index == object_index_from_name_index(extraction.dropship_names[faction]))))
			{
				/* Guide the buyer to the reserved hull until Halo offers a seat. */
				if (run->booked_fare && unit->object.parent_object_index == NONE)
				{
					long ship = object_index_from_name_index(extraction.dropship_names[faction]);
					if (extraction_ride_ticket(run, faction, ship) &&
						object_get_regional_bsp(ship) == object_get_regional_bsp(unit_index) &&
						extraction_transport_at_return(faction, ship) &&
						!(player->action_result == _player_action_result_enter_vehicle && player->action_object_index == ship))
						target = ship;
				}
				break;
			}
			if (objectives_ready)
			{
				target = extraction_air_call_waypoint(faction, unit_index);
				if (target != NONE) break;
				flag = route[_extraction_guidance_call];
				/* A completed authored operation takes priority over optional
				 * resupply. Unscoped runs still follow their normal loot route. */
				if (flag != NONE && VALID_INDEX(run->squad, NUMBEROF(extraction.squads)) &&
					extraction.squads[run->squad].ready_group != NONE) break;
			}
			if (!run->resupply_visited && route[_extraction_guidance_resupply] != NONE &&
				extraction_field_control_in_region(extraction.ground_calls[faction], unit_index))
			{
				short resupply = route[_extraction_guidance_resupply];
				struct scenario_cutscene_flag const *location =
					TAG_BLOCK_GET_ELEMENT(&global_scenario->cutscene_flags, resupply, struct scenario_cutscene_flag);

				/* Approaching the cache advances guidance. Loot is optional and only
				 * the real inventory transaction determines what reaches the stash. */
				if (distance3d(&unit->object.position, &location->position) > 2.f)
					flag = extraction_guidance_next(run, faction, _extraction_guidance_route_outbound,
						&unit->object.position, resupply);
				else
				{
					run->resupply_visited = TRUE;
					extraction_tell(run, objectives_ready ?
						"RESUPPLY SITE | Collect gear, then use the evacuation marker." :
						"RESUPPLY SITE | Collect gear and finish your objectives.");
				}
			}
			break;
		}
		case _extraction_activating:
			if (run->ground_evacuation) flag = route[_extraction_guidance_call];
			else target = extraction_air_call_waypoint(faction, unit_index);
			break;
		case _extraction_ready:
		case _extraction_settling:
			/* The call is ready before the aircraft arrives. Keep the validated
			 * pickup marker until seating, including after an aborted boarding. */
			if (run->phase == _extraction_ready && !run->ground_evacuation &&
				unit->object.parent_object_index == NONE)
				target = extraction_air_call_waypoint(faction, unit_index);
			if (run->ground_evacuation)
			{
				flag = route[_extraction_guidance_bank];
				/* Return waypoints are local to the faction hub. From another scene,
				 * keep the bank direction without consuming coincident waypoints. */
				if (!scenario_uses_regional_gameplay(global_scenario) ||
					(extraction.faction_hub_bsps[faction] != NONE &&
					 object_get_regional_bsp(unit_index) == extraction.faction_hub_bsps[faction]))
					flag = extraction_guidance_next(run, faction, _extraction_guidance_route_return,
						&unit->object.position, flag);
			}
			break;
		default:
			break;
		}
	}
	if (run->guidance_active && run->guidance_flag == flag && run->guidance_object == target &&
		run->guidance_unit == unit_index) return;
	extraction_clear_guidance(run);
	if (flag != NONE || target != NONE)
	{
		if (target != NONE)
			hud_unit_activate_nav_point_with_object(extraction.guidance_arrow, unit_index, target, .35f);
		else
			hud_unit_activate_nav_point_with_flag(extraction.guidance_arrow, unit_index, flag, .35f);
		run->guidance_flag = flag;
		run->guidance_object = target;
		run->guidance_unit = unit_index;
		run->guidance_active = TRUE;
	}
}

static void extraction_update_vacant_squad(short squad, boolean human, long now)
{
	short row = extraction.squads[squad].bot_encounter, bsp;
	struct encounter_definition const *encounter;
	if (row == NONE) return;
	if (human)
	{
		if (extraction.squads[squad].bots_deployed)
		{
			ai_erase(row, NONE, NONE, TRUE);
			extraction.squads[squad].bots_deployed = FALSE;
			platform_log("extraction: human squad %d replaced its bot team", squad + 1);
		}
		return;
	}
	/* Retry unloaded or crowded bases at most once per second. A defeated
	 * team stays defeated until a human squad claims and then vacates it. */
	if (extraction.squads[squad].bots_deployed || now % TICKS_PER_SECOND ||
		extraction_squad_busy(squad, NULL) || !object_header_data ||
		object_header_data->maximum_count - object_header_data->actual_count <= GARBAGE_LIMIT_FREE_OBJECTS_TRIGGER)
		return;
	encounter = TAG_BLOCK_GET_ELEMENT(&global_scenario->ai_encounters, row, struct encounter_definition);
	bsp = encounter->runtime_structure_bsp_reference_index;
	if ((bsp != global_structure_bsp_index_get() && !TEST_FLAG(players_occupied_regional_bsps(), bsp)) ||
		!scenario_structure_bsp_try_and_get(bsp)) return;
	/* The authored roster uses campaign allegiance. Native multiplayer
	 * players use Red/Blue, so set only this admitted vacant encounter's
	 * live team before it places actors. Do not retag encounter data. */
	if (extraction.separate_hubs && global_scenario->type == _scenario_type_multiplayer)
	{
		if (encounter->team_index == _game_team_human) ai_scripting_set_team(row, _team_red);
		else if (encounter->team_index == _game_team_covenant) ai_scripting_set_team(row, _team_blue);
	}
	if (ai_scripting_living_count(row) <= 0) ai_scripting_place(row);
	extraction.squads[squad].bots_deployed = ai_scripting_living_count(row) > 0;
}

void extraction_update(void)
{
	struct data_iterator iterator;
	struct player_datum *player;
	long now, slot;
	short index;
	boolean human_squads[EXTRACTION_SQUADS] = {FALSE};
	extraction_medical_update();
	if (!extraction_requested()) return;
	if (!extraction.bound)
	{
		extraction.survival = !extraction_mode_selected();
		extraction_bind();
	}
	if (!extraction.admitted) return;
	now = game_time_get();
	if (extraction.last_tick != NONE && now < extraction.last_tick)
	{
		extraction_restored(); return;
	}
	if (now == extraction.last_tick) return;
	extraction.last_tick = now;
	if (extraction.suspended)
	{
		if (!extraction.suspension_announced)
		{
			extraction.suspension_announced = TRUE;
			extraction_notice("Saved-world recovery cannot bank gear. Restart this map fresh to deploy safely.");
		}
		return;
	}
	extraction_update_supply();
	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		struct extraction_run *run;
		slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index);
		if (!VALID_INDEX(slot, NUMBEROF(extraction_runs))) continue;
		run = &extraction_runs[slot];
		if (run->player != iterator.datum_index)
		{
			extraction_run_close(run); run->player = iterator.datum_index;
		}
		if (!player->quit_out_of_game)
		{
			if (!extraction.survival && run->overshield_body != NONE)
			{
				struct unit_datum const *body = player->unit_index == run->overshield_body ?
					object_try_and_get_and_verify_type(player->unit_index, _object_mask_biped) : NULL;
				if (!body || TEST_FLAG(body->object.damage_flags, _object_dead_bit))
				{
					run->overshield_body = NONE;
					run->overshields = run->camouflage = 0;
					run->overshield_active = FALSE;
				}
				else if (body->object.shield_vitality <= 1.f &&
					!TEST_FLAG(body->object.damage_flags, _object_shield_over_charging_bit))
					run->overshield_active = FALSE;
			}
			if (extraction.survival)
			{
				short outcome = coop_enemies_firefight_outcome();
				/* A lost reservation can reflect an account change on a live
				 * biped. Only a new native spawn may start the next life. */
				if (!outcome && (run->phase == _extraction_hub ||
					(run->phase == _extraction_lost && player->unit_index != run->unit)) &&
					(!run->blocked || (unsigned long)now - (unsigned long)run->retry_tick >= TICKS_PER_SECOND))
				{
					struct game_modes_inventory owned;
					if (game_modes_inventory_capture(run->player, &owned))
					{
						run->retry_tick = now;
						extraction_deploy(run, player, TRUE, GEAR_LOADOUT_WEAPONS);
					}
				}
				if (outcome > 0 && (run->phase == _extraction_deployed || run->phase == _extraction_activating)) run->phase = _extraction_ready;
				else if (outcome < 0 && (run->phase == _extraction_deployed || run->phase == _extraction_activating || run->phase == _extraction_ready)) extraction_lose_run(run);
			}
			else if (global_scenario->type != _scenario_type_solo)
				extraction_brief_regional_player(run, player);
			extraction_update_run(run, player, now);
			extraction_update_guidance(run, player);
			if (VALID_INDEX(run->squad, NUMBEROF(human_squads))) human_squads[run->squad] = TRUE;
			if (extraction.suspended)
			{
				/* Clear the published aircraft signals before HaloScript runs
				 * again. Other passengers must keep their live inventory. */
				extraction_transport_readiness();
				return;
			}
		}
	}
	for (index = 0; index < NUMBEROF(extraction_runs); index++)
	{
		player = player_try_and_get(extraction_runs[index].player);
		if (extraction_runs[index].player != NONE && (!player || player->quit_out_of_game)) extraction_run_close(&extraction_runs[index]);
	}
	extraction_transport_readiness();
	extraction_transport_completions();
	for (index = 0; index < NUMBEROF(extraction.squads); index++)
		extraction_update_vacant_squad(index, human_squads[index], now);
	for (index = 0; index < NUMBEROF(extraction.squads); index++)
		if (!extraction.survival && extraction.squads[index].operation && !extraction.squads[index].notified &&
			!extraction_squad_busy(index, NULL))
		{
			char script[32], text[128];
			boolean banked = extraction.squads[index].banked;
			extraction.squads[index].notified = TRUE;
			if (!banked && extraction.squads[index].unconfirmed_escape) continue;
			snprintf(script, sizeof(script), "forerunner_squad_%02d_%s", index + 1, banked ? "complete" : "aborted");
			platform_log("extraction: squad %d operation %lu settled; authored %s %s", index + 1,
				extraction.squads[index].operation, banked ? "completion" : "abort",
				extraction_wake_mission_script(script, TRUE) ? "woken" : "absent or unsupported");
			snprintf(text, sizeof(text), "SQUAD %02d READY | %s Redeploy at the hub.", index + 1,
				banked ? "Survivors banked." : "Operation lost.");
			/* Never bury a survivor's personal receipt under a same-tick redeploy prompt. */
			for (short slot = 0; slot < NUMBEROF(extraction_runs); slot++)
			{
				struct extraction_run *member = &extraction_runs[slot];
				if (member->squad == index && !(member->phase == _extraction_returned &&
					member->squad_operation == extraction.squads[index].operation &&
					member->report.ready && member->report.mission))
					extraction_tell(member, text);
			}
		}
	/* The optional authored continuation runs once per fresh map, after actual
	 * native consumption and durable banking for every living survivor. It
	 * owns objectives only; gear remains owned by the existing settlement. */
	if (!extraction.survival && !extraction.completion_notified && extraction_players_returned())
	{
		extraction.completion_notified = TRUE;
		if (extraction_wake_mission_script("forerunner_extraction_complete", FALSE))
			platform_log("extraction: all survivors banked; authored completion woken");
	}
}

boolean extraction_survival_settlement_pending(void)
{
	short index;
	if (!extraction.survival || !extraction.admitted || extraction.suspended ||
		!coop_enemies_firefight_gear_active() || !coop_enemies_firefight_outcome()) return FALSE;
	for (index = 0; index < NUMBEROF(extraction_runs); index++)
	{
		struct extraction_run const *run = &extraction_runs[index];
		struct player_datum *player = player_try_and_get(run->player);
		if (!player || player->quit_out_of_game) continue;
		/* The director can reach its deadline before the next inventory tick.
		 * Defeat must finish loss writes, and either outcome may owe a refund. */
		if (run->phase == _extraction_deployed || run->phase == _extraction_activating ||
			run->phase == _extraction_ready || run->phase == _extraction_settling ||
			run->phase == _extraction_losing || run->phase == _extraction_cancelling)
			return TRUE;
	}
	return FALSE;
}

static boolean extraction_players_returned(void)
{
	struct data_iterator iterator;
	struct player_datum *player;
	short survivors = 0;
	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		long slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index);
		struct unit_datum *unit;
		if (player->quit_out_of_game) continue;

		if (player->unit_index == NONE) continue;
		unit = (struct unit_datum *)object_try_and_get_and_verify_type(player->unit_index, _object_mask_biped);
		if (!unit || unit->unit.player_index != iterator.datum_index) return FALSE;
		if (TEST_FLAG(unit->object.damage_flags, _object_dead_bit)) continue;
		if (extraction_unit_pending_death(unit)) return FALSE;
		if (!VALID_INDEX(slot, NUMBEROF(extraction_runs)) || extraction_runs[slot].player != iterator.datum_index ||
			extraction_runs[slot].phase != _extraction_returned || extraction_runs[slot].unit != player->unit_index ||
			!extraction_gear_owner_current(&extraction_runs[slot], player) ||
			extraction_medical_incapacitated(player->unit_index) ||
			!extraction_at_return(&extraction_runs[slot], player->unit_index)) return FALSE;
		survivors++;
	}
	return survivors > 0;
}

boolean extraction_survival_evacuation_ready(void)
{
	return extraction.survival && extraction.admitted && extraction.evacuation && !extraction.suspended &&
		extraction_requested() && coop_enemies_firefight_outcome() == 0 && extraction_players_returned();
}

static void extraction_medical_reset(void)
{
	short index;
	medical_enabled = config_boolean("game.revive");
	medical_received = medical_restored = medical_resume = FALSE;
	medical_tick = NONE;
	medical_seconds = PIN(config_integer("game.revive_seconds"), 1, 30);
	medical_bleed_seconds = PIN(config_integer("game.revive_bleed_seconds"), 5, 180);
	memset(medical_players, 0, sizeof(medical_players));
	for (index = 0; index < NUMBEROF(medical_players); index++)
	{
		medical_players[index].player = medical_players[index].unit = medical_players[index].healer = NONE;
		medical_players[index].received_tick = NONE;
	}
}

static long extraction_medical_slot(long unit_index)
{
	struct unit_datum *unit = (struct unit_datum *)object_try_and_get_and_verify_type(unit_index, _object_mask_biped);
	struct player_datum *player;
	long slot;
	if (!unit || unit->unit.player_index == NONE) return NONE;
	slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(unit->unit.player_index);
	player = player_try_and_get(unit->unit.player_index);
	if (!VALID_INDEX(slot, NUMBEROF(medical_players)) || !player || player->quit_out_of_game || player->unit_index != unit_index) return NONE;
	if (medical_players[slot].unit != unit_index || medical_players[slot].player != unit->unit.player_index)
	{
		memset(&medical_players[slot], 0, sizeof(medical_players[slot]));
		medical_players[slot].player = unit->unit.player_index;
		medical_players[slot].unit = unit_index;
		medical_players[slot].healer = medical_players[slot].received_tick = NONE;
		medical_players[slot].last_damage = game_time_get() - 2 * TICKS_PER_SECOND;
	}
	return slot;
}

/* The native checkpoint owns health. Only remember which bodies have spent
 * their one rescue, alongside the matching in-session co-op roster. */
boolean extraction_medical_checkpoint(long *spent_units, long count)
{
	long i;
	if (!medical_enabled || medical_restored || extraction_requested() || count < NUMBEROF(medical_players))
		return FALSE;
	for (i = 0; i < NUMBEROF(medical_players); i++)
		spent_units[i] = medical_players[i].used ? medical_players[i].unit : NONE;
	return TRUE;
}

void extraction_medical_resume(const long *players, const long *spent_units, long count)
{
	long i;
	if (!medical_restored || extraction_requested() || count < NUMBEROF(medical_players)) return;
	for (i = 0; i < NUMBEROF(medical_players); i++)
	{
		if (players[i] != NONE && spent_units[i] != NONE &&
			extraction_medical_slot(spent_units[i]) == i && medical_players[i].player == players[i])
			medical_players[i].used = TRUE;
	}
	/* Resolve critically wounded bodies through native death first. */
	medical_resume = TRUE;
}

boolean extraction_medical_incapacitated(long unit_index)
{
	struct unit_datum *unit;
	struct player_datum *player;
	long slot;
	if (!medical_enabled && !medical_received) return FALSE;
	unit = (struct unit_datum *)object_try_and_get_and_verify_type(unit_index, _object_mask_biped);
	if (!unit || unit->unit.player_index == NONE || TEST_FLAG(unit->object.damage_flags, _object_dead_bit)) return FALSE;
	player = player_try_and_get(unit->unit.player_index);
	if (!player || player->quit_out_of_game || player->unit_index != unit_index) return FALSE;
	slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(unit->unit.player_index);
	return VALID_INDEX(slot, NUMBEROF(medical_players)) && medical_players[slot].downed &&
		medical_players[slot].player == unit->unit.player_index && medical_players[slot].unit == unit_index &&
		unit->object.body_vitality <= 0.f &&
		(!network_game_distributed_client() || medical_players[slot].epoch == network_distributed_epoch());
}

boolean extraction_medical_predictable(short absolute_player_index)
{
	return !VALID_INDEX(absolute_player_index, NUMBEROF(medical_players)) ||
		!extraction_medical_incapacitated(medical_players[absolute_player_index].unit);
}

boolean extraction_medical_ally_incapacitated(long viewer_unit, long target_unit)
{
	struct unit_datum *viewer, *target;
	struct player_datum *player;
	if (!game_in_progress() || cinematic_in_progress() || viewer_unit == target_unit ||
		!extraction_medical_incapacitated(target_unit) || extraction_medical_incapacitated(viewer_unit)) return FALSE;
	viewer = (struct unit_datum *)object_try_and_get_and_verify_type(viewer_unit, _object_mask_biped);
	/* A living client's tiny positive health can quantize to zero. Native
	 * death flags and received incapacitation, not a positive-health guess,
	 * decide whether this owned body can see allies who need assistance. */
	if (!viewer || viewer->unit.player_index == NONE || !(viewer->object.body_vitality >= 0.f) ||
		TEST_FLAG(viewer->object.damage_flags, _object_dead_bit) ||
		extraction_unit_pending_death(viewer)) return FALSE;
	player = player_try_and_get(viewer->unit.player_index);
	if (!player || player->quit_out_of_game || player->unit_index != viewer_unit) return FALSE;
	target = unit_get(target_unit);
	return !extraction_unit_pending_death(target) &&
		!game_team_is_enemy(viewer->object.owner_team_index, target->object.owner_team_index);
}

boolean extraction_medical_network_enabled(void)
{
	unsigned int epoch = network_distributed_epoch();
	return medical_enabled && game_in_progress() && game_connection() == _game_connection_network_server &&
		network_coop_active() && epoch && epoch <= 65535;
}

static boolean extraction_medical_host(void)
{
	if (!medical_enabled || medical_restored || !game_in_progress() || network_game_distributed_client() ||
		!global_scenario || global_scenario->type != _scenario_type_solo || cinematic_in_progress()) return FALSE;
	if (game_connection() == _game_connection_local) return TRUE;
#ifdef HALO_GAME_BROWSER
	return extraction_medical_network_enabled() && delta_peer_game_room_has(_delta_capability_coop) &&
		delta_peer_game_room_has(_delta_capability_object_sync);
#else
	return FALSE;
#endif
}

void extraction_medical_network_state(long unit_index, boolean downed, unsigned int epoch, unsigned short tick)
{
	long slot, stamp, age;
	if (!game_in_progress() || !network_game_distributed_client() || !network_coop_active() || !epoch ||
		epoch != network_distributed_epoch()) return;
	age = (short)((unsigned short)game_time_get() - tick);
	if (age < -15 || age > NETWORK_RULES_TIME_WINDOW_TICKS) return;
	stamp = game_time_get() - age;
	slot = extraction_medical_slot(unit_index);
	if (slot == NONE || (medical_players[slot].epoch == epoch && medical_players[slot].received_tick != NONE &&
		stamp <= medical_players[slot].received_tick)) return;
	medical_players[slot].epoch = epoch;
	medical_players[slot].received_tick = stamp;
	if (downed != medical_players[slot].downed)
		platform_log("medical: client player %ld incapacitation %d at native epoch %u", slot, downed, epoch);
	medical_players[slot].downed = downed;
	medical_received = TRUE;
}

boolean extraction_medical_lethal(long unit_index)
{
	struct unit_datum *unit;
	struct data_iterator iterator;
	struct player_datum *ally;
	char message[128];
	long slot;
	if (!extraction_medical_host()) return FALSE;
	unit = (struct unit_datum *)object_try_and_get_and_verify_type(unit_index, _object_mask_biped);
	if (!unit || unit->object.parent_object_index != NONE || !unit_controllable(unit_index) ||
		!(unit->object.body_vitality < 0.f) || unit->object.body_vitality < -1.f ||
		TEST_FLAG(unit->object.damage_flags, _object_dead_bit) ||
		extraction_unit_pending_death(unit)) return FALSE;
	slot = extraction_medical_slot(unit_index);
	if (slot == NONE || medical_players[slot].used) return FALSE;
	medical_players[slot].used = medical_players[slot].downed = TRUE;
	medical_players[slot].deadline = game_time_get() + medical_bleed_seconds * TICKS_PER_SECOND;
	medical_players[slot].last_damage = game_time_get();
	unit->object.body_vitality = 0.f;
	object_deplete_shield(unit_index);
	platform_log("medical: player %ld incapacitated alive; native unit %ld", slot, unit_index);
	snprintf(message, sizeof(message), "DOWNED | %lds to bleedout. Ally: hold Action nearby.",
		medical_bleed_seconds);
	extraction_player_notice(medical_players[slot].player, message);
	data_iterator_new(&iterator, player_data);
	while ((ally = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
		if (extraction_medical_ally_incapacitated(ally->unit_index, unit_index))
			extraction_player_notice(iterator.datum_index, "ALLY DOWN | Hold Action nearby for biofoam. Avoid combat.");
	return TRUE;
}

void extraction_medical_damaged(long unit_index)
{
	long slot;
	if (!medical_enabled || network_game_distributed_client()) return;
	slot = extraction_medical_slot(unit_index);
	if (slot != NONE) medical_players[slot].last_damage = game_time_get();
}

static boolean extraction_medical_reach(long healer, long target)
{
	struct unit_datum *from = unit_get(healer), *to = unit_get(target);
	real_vector3d delta;
	struct collision_result collision;
	delta.i = to->object.bounding_sphere_center.x - from->object.bounding_sphere_center.x;
	delta.j = to->object.bounding_sphere_center.y - from->object.bounding_sphere_center.y;
	delta.k = to->object.bounding_sphere_center.z - from->object.bounding_sphere_center.z;
	if (delta.i * delta.i + delta.j * delta.j + delta.k * delta.k > 2.25f ||
		from->object.parent_object_index != NONE || to->object.parent_object_index != NONE ||
		game_team_is_enemy(from->object.owner_team_index, to->object.owner_team_index)) return FALSE;
	return !collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_objects_bit) |
		FLAG(_collision_test_front_facing_surfaces_bit) | FLAG(_collision_test_back_facing_surfaces_bit),
		&from->object.bounding_sphere_center, &delta, healer, &collision) || collision.object_index == target;
}

void extraction_medical_control(long player_index, struct player_action *action)
{
	struct player_datum *player = player_try_and_get(player_index);
	struct unit_datum *unit;
	long slot, target, choice = NONE, now = game_time_get();
	real nearest = 0.f;
	unsigned long combat = FLAG(_unit_control_weapon_primary_trigger_bit) | FLAG(_unit_control_weapon_secondary_trigger_bit) |
		FLAG(_unit_control_throw_grenade_bit) | FLAG(_unit_control_use_equipment_bit) | FLAG(_unit_control_weapon_reload_bit) |
		FLAG(_unit_control_user_animation1_bit);
	if (!player || player->quit_out_of_game || !action || player->unit_index == NONE) return;
	if (!medical_enabled && !medical_received) return;
	unit = (struct unit_datum *)object_try_and_get_and_verify_type(player->unit_index, _object_mask_biped);
	if (!unit || unit->unit.player_index != player_index) return;
	if (extraction_medical_incapacitated(player->unit_index))
	{
		action->control_flags = FLAG(_unit_control_crouch_modifier_bit);
		action->throttle.i = action->throttle.j = action->primary_trigger = 0.f;
		action->desired_zoom_level = NONE;
		action->desired_weapon_index = unit->unit.current_weapon_index;
		return;
	}
	/* The native queue latches Action to its first tick. Its unlatched
	 * long-hold swap gesture is the existing continuous Action signal. */
	if (!extraction_medical_host() || !(action->control_flags &
		(FLAG(_unit_control_action_bit) | FLAG(_unit_control_swap_weapons_bit))) ||
		(action->control_flags & combat) || action->primary_trigger > 0.f) return;
	slot = extraction_medical_slot(player->unit_index);
	if (slot == NONE || now - medical_players[slot].last_damage < 2 * TICKS_PER_SECOND) return;
	if (TEST_FLAG(unit->object.damage_flags, _object_dead_bit) || extraction_unit_pending_death(unit) ||
		!unit_controllable(player->unit_index) ||
		unit_is_busy(player->unit_index) || (action->desired_weapon_index != NONE &&
		action->desired_weapon_index != unit->unit.current_weapon_index)) return;
	for (target = 0; target < NUMBEROF(medical_players); target++)
	{
		struct unit_datum *casualty;
		real_vector3d delta;
		real distance;
		boolean continuing;
		if (!medical_players[target].downed || !extraction_medical_incapacitated(medical_players[target].unit) ||
			extraction_unit_pending_death(unit_get(medical_players[target].unit)) ||
			now - medical_players[target].last_damage < 2 * TICKS_PER_SECOND) continue;
		continuing = medical_players[target].healer == player_index && medical_players[target].healer_unit == player->unit_index &&
			now - medical_players[target].last_control <= 1;
		if (!continuing && medical_players[target].healer != NONE && now - medical_players[target].last_control <= 1) continue;
		casualty = unit_get(medical_players[target].unit);
		delta.i = casualty->object.bounding_sphere_center.x - unit->object.bounding_sphere_center.x;
		delta.j = casualty->object.bounding_sphere_center.y - unit->object.bounding_sphere_center.y;
		delta.k = casualty->object.bounding_sphere_center.z - unit->object.bounding_sphere_center.z;
		distance = delta.i * delta.i + delta.j * delta.j + delta.k * delta.k;
		if (!(distance <= 2.25f) || (!continuing && choice != NONE && distance >= nearest) ||
			!extraction_medical_reach(player->unit_index, medical_players[target].unit)) continue;
		choice = target; nearest = distance;
		/* Keep a valid treatment stable when another casualty approaches.
		 * A new hold selects the nearest available ally, not the lowest slot. */
		if (continuing) break;
	}
	if (choice == NONE) return;
	target = choice;
	if (!(action->control_flags & FLAG(_unit_control_swap_weapons_bit)))
	{
		/* Consume the initial press near the casualty, before native
		 * reload/pickup handling. Treatment waits for an actual hold. */
		action->control_flags = 0;
		return;
	}
	if (medical_players[target].healer != player_index || medical_players[target].healer_unit != player->unit_index ||
		now - medical_players[target].last_control > 1)
	{
		medical_players[target].healer = player_index; medical_players[target].healer_unit = player->unit_index;
		medical_players[target].progress = 0;
		platform_log("medical: player %ld begins biofoam for player %ld", slot, target);
	}
	/* Held Action also generates the native weapon-swap gesture. Consume
	 * it with treatment; a separate weapon selection above still cancels. */
	action->control_flags = 0; action->throttle.i = action->throttle.j = action->primary_trigger = 0.f;
	if (medical_players[target].last_control == now) return;
	medical_players[target].last_control = now;
	medical_players[target].progress++;
	if (medical_players[target].progress % TICKS_PER_SECOND == 0 &&
		medical_players[target].progress < medical_seconds * TICKS_PER_SECOND)
	{
		char message[128];
		snprintf(message, sizeof(message), "BIOFOAM | %ld/%ld seconds. Hold Action; stay close, avoid combat.",
			medical_players[target].progress / TICKS_PER_SECOND, medical_seconds);
		extraction_player_notice(player_index, message);
	}
}

static void extraction_medical_update(void)
{
	long index, now = game_time_get();
	if ((!medical_enabled && !medical_received) || !game_in_progress() || now == medical_tick) return;
	medical_tick = now;
	for (index = 0; index < NUMBEROF(medical_players); index++)
	{
		struct player_datum *player = player_try_and_get(medical_players[index].player);
		struct unit_datum *unit = (struct unit_datum *)object_try_and_get_and_verify_type(medical_players[index].unit, _object_mask_biped);
		if (!medical_players[index].downed) continue;
		if (!unit || TEST_FLAG(unit->object.damage_flags, _object_dead_bit))
		{
			medical_players[index].downed = FALSE; continue;
		}
		if (network_game_distributed_client()) continue;
		if (unit->unit.player_index != NONE && unit->unit.player_index != medical_players[index].player)
		{
			medical_players[index].downed = FALSE;
			continue;
		}
		/* An authored native repair may help a living Spartan too. It never
		 * clears the dead bit or permits this body another free incapacitation. */
		if (unit->object.body_vitality > 0.f)
		{
			medical_players[index].downed = FALSE; continue;
		}
		if (!player || player->quit_out_of_game || player->unit_index != medical_players[index].unit ||
			unit->unit.player_index != medical_players[index].player || now >= medical_players[index].deadline || medical_restored)
		{
			if (!extraction_unit_pending_death(unit))
			{
				platform_log("medical: player %ld pending native death; revive refused", index);
				unit_kill(medical_players[index].unit);
			}
			continue;
		}
		/* Host-clock reminders use existing private notices, not a client
		 * countdown or another replicated medical timer. */
		{
			long remaining = medical_players[index].deadline - now;
			if (!cinematic_in_progress() && !extraction_unit_pending_death(unit) &&
				remaining > 0 && remaining < medical_bleed_seconds * TICKS_PER_SECOND &&
				remaining % TICKS_PER_SECOND == 0 &&
				(remaining <= 5 * TICKS_PER_SECOND || remaining % (5 * TICKS_PER_SECOND) == 0))
			{
				char message[128];
				snprintf(message, sizeof(message), "BLEEDOUT | %ld seconds. An ally must hold Action nearby.", remaining / TICKS_PER_SECOND);
				extraction_player_notice(medical_players[index].player, message);
			}
		}
		if (medical_players[index].healer != NONE)
		{
			struct player_datum *healer = player_try_and_get(medical_players[index].healer);
			long healer_slot = healer ? extraction_medical_slot(healer->unit_index) : NONE;
			/* Resolve after damage/physics: a hit or displacement on the final
			 * treatment tick must cancel, not heal first and hide the interruption. */
			if (!healer || healer_slot == NONE || medical_players[healer_slot].player != medical_players[index].healer ||
				healer->unit_index != medical_players[index].healer_unit ||
				medical_players[index].last_control != now ||
				now - medical_players[index].last_damage < 2 * TICKS_PER_SECOND ||
				now - medical_players[healer_slot].last_damage < 2 * TICKS_PER_SECOND ||
				extraction_medical_incapacitated(healer->unit_index) ||
				unit_is_busy(healer->unit_index) ||
				TEST_FLAG(unit_get(healer->unit_index)->object.damage_flags, _object_dead_bit) ||
				extraction_unit_pending_death(unit_get(healer->unit_index)) || extraction_unit_pending_death(unit) ||
				!extraction_medical_reach(healer->unit_index, medical_players[index].unit))
			{
				extraction_player_notice(medical_players[index].healer, "BIOFOAM INTERRUPTED | Hold Action again nearby after combat.");
				medical_players[index].healer = NONE; medical_players[index].progress = 0;
			}
			else if (medical_players[index].progress >= medical_seconds * TICKS_PER_SECOND)
			{
				unit->object.body_vitality = .25f;
				medical_players[index].downed = FALSE;
				platform_log("medical: player %ld revived alive by player %ld; native unit preserved", index,
					DATUM_INDEX_TO_ABSOLUTE_INDEX(medical_players[index].healer));
				extraction_player_notice(medical_players[index].player, "STABILIZED | Back on your feet. Another lethal injury is fatal.");
				extraction_player_notice(medical_players[index].healer, "BIOFOAM COMPLETE | Ally stabilized. Native health rules resume.");
			}
		}
	}
	if (medical_restored && !network_game_distributed_client())
	{
		struct data_iterator iterator;
		struct player_datum *player;
		data_iterator_new(&iterator, player_data);
		while ((player = data_iterator_next(&iterator)) != NULL)
		{
			struct unit_datum *unit = (struct unit_datum *)object_try_and_get_and_verify_type(player->unit_index, _object_mask_biped);
			/* A restored player reference can outlive ownership of its biped.
			 * Native death is deferred and quarantine can span multiple ticks. */
			if (unit && unit->unit.player_index == iterator.datum_index && unit->object.body_vitality <= 0.f &&
				!TEST_FLAG(unit->object.damage_flags, _object_dead_bit) && !extraction_unit_pending_death(unit))
				unit_kill(player->unit_index);
		}
		if (medical_resume) medical_restored = medical_resume = FALSE;
	}
}
