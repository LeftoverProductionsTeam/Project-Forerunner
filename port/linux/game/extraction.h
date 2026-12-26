/* Native timerless Extraction interactions. Gameplay acceptance UNVERIFIED.
   SPDX-License-Identifier: AGPL-3.0-or-later */
#ifndef HALO_EXTRACTION_H
#define HALO_EXTRACTION_H

#define EXTRACTION_REGIONAL_POOLS_FEATURE "extraction.regional_pools.v1"
#define EXTRACTION_REGIONAL_POOLS_QUANTITIES_FEATURE "extraction.regional_pools.v2"

enum
{
	EXTRACTION_POOL_REGIONS_MAXIMUM = 64,
	EXTRACTION_POOL_ROWS_MAXIMUM = 1024,
	EXTRACTION_POOL_WEAPONS_PER_REGION = 3,
	EXTRACTION_POOL_DRAW_MAXIMUM = 8,
	EXTRACTION_POOL_ENCOUNTERS_MAXIMUM = 128
};

struct extraction_pool_region
{
	short bsp_index;
	short player_starts[2];
	short weapon_first, weapon_count;
	short vehicle_first, vehicle_count;
	short equipment_first, equipment_count;
	short encounter_first, encounter_count;
	short weapons_to_draw, equipment_to_draw, vehicles_to_draw, encounters_to_draw;
};

/* Zero-based compiled scenario rows, with logical regions independent of BSPs. */
enum { EXTRACTION_STORE_LIMIT = 32 };
struct extraction_store
{
	short count, bsp, zone, cargo, delivered, aborted, approach, release, departure, route;
	float position[3];
	struct {
		char path[256], kind[5];
		unsigned long price, id;
	} offers[EXTRACTION_STORE_LIMIT];
};

struct extraction_pool_map
{
	/* One existing HQ-to-field passenger route per faction. Zero keeps legacy free boarding. */
	unsigned long fares[2];
	char destinations[2][32];
	boolean custom_stores;
	struct extraction_store stores[2];
	short region_count;
	short weapon_rows[EXTRACTION_POOL_ROWS_MAXIMUM];
	short vehicle_rows[EXTRACTION_POOL_ROWS_MAXIMUM];
	short equipment_rows[EXTRACTION_POOL_ROWS_MAXIMUM];
	short encounter_rows[EXTRACTION_POOL_ENCOUNTERS_MAXIMUM];
	struct extraction_pool_region regions[EXTRACTION_POOL_REGIONS_MAXIMUM];
};

struct extraction_pool_map const *extraction_regional_pool_map(void);

void extraction_select_solo(boolean operation);
boolean extraction_mode_selected(void);
boolean extraction_map_can_bank(void);
void extraction_reset(void);
/* A restored world may contain items already committed to a stash. Banking
   stays disabled until a fresh map replaces that world. */
void extraction_restored(void);
void extraction_update(void);
/* Shared operation/Survival notices use the existing chat and native-HUD
 * fallback, independent of whether gear recovery is enabled. */
void extraction_notice(char const *text);
void extraction_player_notice(long player_index, char const *text);
void extraction_trace_player_damage(long victim, long source, long source_player, long definition, real amount, boolean killing);
/* A valid opted-in hub/run stays on its map for return and redeployment.
   Requires native hub markers; remote gear needs a host-bound identity.
   Maps naming extraction_pelican/extraction_spirit additionally require a real
   assigned seat at the LZ, continuous boarding to the return hub and an ended
   native cinematic. Transport gameplay remains UNVERIFIED. */
boolean extraction_owns_map(void);
boolean extraction_restart_required(void);
boolean extraction_overshield_collect(long player);
boolean extraction_camouflage_collect(long player);
boolean extraction_camouflage_use(long player, boolean consume);
boolean extraction_overshield_activate(long player);
boolean extraction_overshield_preserve(long unit);
short extraction_equipment_hud_count(long player, long unit, boolean camouflage);
boolean extraction_regional_hud_active(void);
/* Host-owned radio labels for an opted-in operation, not native game teams.
 * NONE preserves ordinary co-op. A missing player gets a machine-private label
 * that also isolates a machine whose local players belong to different groups. */
short extraction_voice_group(long player_index, long machine_index);
/* Optional reserved static object_list helpers, compiled as ordinary HSC.
 * TRUE handles the name, returning only this operation's living participants
 * or NONE when unavailable. Requires exact authored co-op script policy. */
boolean extraction_script_players(char const *name, long *object_list);
/* Ordinary static hud_message helpers notify only this operation's eligible
 * squad participants after native HSC evaluation. Return value stays native. */
boolean extraction_script_notice(char const *name, short message_index);
/* Native sound-returning HSC helper; entire receiving machine must belong to
 * the eligible audience. No microphone use or new voice protocol. */
boolean extraction_script_radio(char const *name, long sound);
/* TRUE handles a real host-owned wipe without rewinding the world. If allocation
   fails, the caller retains its native loss timer and retries. */
boolean extraction_respawn_after_loss(void);
/* Optional authored native character/profile for this faction's hub respawn.
 * False preserves the ordinary campaign/multiplayer spawn definition. */
boolean extraction_player_spawn_profile(long player_index, long *biped, short *profile, short *variant);
struct player_starting_location;
short extraction_player_spawn_bsp(long player_index);
boolean extraction_player_start_allowed(long player_index, struct player_starting_location const *start);
/* Called by the native control-use path. TRUE consumes refused or storage
 * actions. FALSE preserves ordinary controls and the authored state/effect
 * transition after successful deployment or activation, for native HaloScript. */
boolean extraction_control_touched(long control_index, long unit_index);
boolean extraction_field_input(long player_index, unsigned long control_flags);
wchar_t const *extraction_control_prompt(long control_index);
enum extraction_terminal_action
{
	_extraction_terminal_deposit,
	_extraction_terminal_deposit_selected,
	_extraction_terminal_deposit_powerup,
	_extraction_terminal_withdraw_powerup,
	_extraction_terminal_withdraw,
	_extraction_terminal_primary,
	_extraction_terminal_secondary,
	_extraction_terminal_sell,
	_extraction_terminal_deploy,
	_extraction_terminal_deploy_starter,
	_extraction_terminal_supply_buy,
	_extraction_terminal_supply_cancel,
	_extraction_terminal_deploy_unarmed, _extraction_terminal_deploy_one,
	_extraction_terminal_squad,
	_extraction_terminal_field_weapon, _extraction_terminal_field_powerup, _extraction_terminal_field_evac,
	_extraction_terminal_deploy_reserve_one, _extraction_terminal_deploy_reserve_two,
	_extraction_terminal_reserve_first, _extraction_terminal_reserve_second,
	_extraction_terminal_book_ride, _extraction_terminal_cancel_ride,
	_extraction_terminal_bank_ammo, _extraction_terminal_refill_ammo
};
enum { EXTRACTION_SUPPLY_PRODUCTS = 3, EXTRACTION_TERMINAL_SQUADS = 32 };
struct extraction_supply_product
{
	char const *label, *path;
	unsigned long price;
	unsigned long group;
};
extern struct extraction_supply_product const extraction_supply_catalog[EXTRACTION_SUPPLY_PRODUCTS];
#include "game_modes.h"
enum { EXTRACTION_REPORT_LINE_LENGTH = 58, EXTRACTION_REPORT_MAX_PAGES = 6 };
struct extraction_terminal_item
{
	char name[48];
	long definition, object;
	short loaded, spare;
	long loose_rounds;
	boolean available, recovered, can_bank_ammo, can_refill_ammo;
};
struct extraction_carried_view
{
	short count, grenades[2], overshields, camouflage;
	struct extraction_terminal_item items[GAME_MODES_INVENTORY_WEAPONS];
};
#if defined(HALO_GAME_BROWSER) && defined(HALO_GUIDE) && !defined(HALO_WEB)
struct extraction_terminal_view
{
	unsigned long generation, credits;
	short count, grenades[2], overshields, camouflage;
	boolean overshields_enabled;
	char const *field_air_reason, *field_ground_reason;
	boolean field_air_ready;
	char const *field_objective;
	char ride_label[80];
	unsigned long held_fare;
	boolean supply_available, supply_pending, supply_owned;
	char const *supply_status;
	short supply_count;
	struct extraction_supply_product const *products;
	long supply_icons[EXTRACTION_STORE_LIMIT];
	char primary[48], secondary[48];
	short report_pages, squad_count, selected_squad;
	short squads[EXTRACTION_TERMINAL_SQUADS];
	char const *mission_titles[EXTRACTION_TERMINAL_SQUADS], *mission_briefings[EXTRACTION_TERMINAL_SQUADS];
	char report_title[EXTRACTION_REPORT_LINE_LENGTH];
	long report_definitions[EXTRACTION_REPORT_MAX_PAGES];
	char report[EXTRACTION_REPORT_MAX_PAGES][2][EXTRACTION_REPORT_LINE_LENGTH];
	struct extraction_terminal_item items[32];
	struct extraction_carried_view carried;
};
boolean ui_widget_request_extraction_terminal(long player, long unit, long control, boolean store);
boolean extraction_terminal_take_report(long player, long unit, long control);
boolean extraction_terminal_active(long player, long unit, long control);
boolean extraction_terminal_read(long player, long unit, long control, struct extraction_terminal_view *view);
boolean extraction_terminal_read_wallet(long player, long unit, long control, struct extraction_terminal_view *view);
char const *extraction_terminal_apply(long player, long unit, long control, unsigned long generation,
	enum extraction_terminal_action action, long index, short grenade_type);
#endif
/* Host-only admission for opted-in named transports. Ordinary vehicles, NPC
 * pilots and authoritative client seat replay keep the native path. */
boolean extraction_transport_can_board(long unit_index, long vehicle_index, short seat_index);
boolean extraction_transport_allows_inactive_attachment(long vehicle_index, struct unit_datum const *attachment);
/* True only for an occupied evacuation already inside a dedicated return pad. */
boolean extraction_transport_brake_at_pad(long vehicle_index);
/* Scope the native idle-pilot power cut to a named grounded field transfer. */
boolean extraction_transport_idle_at_pad(long vehicle_index);
/* Native voluntary player exits from transports with authored landing signals. */
struct unit_datum;
boolean extraction_transport_can_disembark(struct unit_datum const *passenger);
boolean extraction_transport_awaits_bank(long unit_index, struct unit_datum const *passenger);
wchar_t const *extraction_transport_passenger_prompt(struct unit_datum const *passenger);
boolean extraction_transport_uses_hover_exit(struct unit_datum const *passenger);
/* Revoke the host's crew-ready signal when native boarding or disembarkation starts. */
void extraction_transport_seat_transition_started(struct unit_datum const *passenger);
/* Clear the host's landed and boarded outputs when native playback takes control. */
void extraction_transport_recording_started(long unit_index);
/* The existing Firefight director delays lobby return only while a living
 * winner's shared gear recovery is pending. No extra wave/lives director. */
boolean extraction_survival_settlement_pending(void);
/* Existing director result gate: every living player recovered and physically
 * in the authored return hub. False for missing bindings, zero survivors,
 * pending writes, failed/ended encounters or a restored world. */
boolean extraction_survival_evacuation_ready(void);

struct player_action;
/* Optional native medical control: downed is alive, never a cleared dead bit.
 * Epoch/tick metadata reuses negotiated Delta object sync; legacy stays stock. */
boolean extraction_medical_incapacitated(long unit_index);
/* Read-only local guidance and host notices share actual medical ownership and
 * native allegiance. No spectator/enemy positions or new network state. */
boolean extraction_medical_ally_incapacitated(long viewer_unit, long target_unit);
boolean extraction_medical_predictable(short absolute_player_index);
boolean extraction_medical_network_enabled(void);
void extraction_medical_network_state(long unit_index, boolean downed, unsigned int epoch, unsigned short tick);
void extraction_medical_control(long player_index, struct player_action *action);
boolean extraction_medical_lethal(long unit_index);
boolean extraction_medical_checkpoint(long *spent_units, long count);
void extraction_medical_resume(const long *players, const long *spent_units, long count);
void extraction_npc_eliminated(long unit_index, long player_index);
void extraction_medical_damaged(long unit_index);

#endif
