/* One native, host-owned gear record shared by Extraction and Survival.
 * This is not a client claim, tag importer or native game-state checkpoint.
 * SPDX-License-Identifier: AGPL-3.0-or-later */
#ifndef HALO_GEAR_H
#define HALO_GEAR_H

#include "game_modes.h"

#define GEAR_CAPACITY 32
#define GEAR_OVERSHIELD_CARRY 3
#define GEAR_OVERSHIELD_BANK 32
#define GEAR_LOADOUT_WEAPONS 2
#define GEAR_ID_BYTES 16
#define GEAR_WEAPON_SALE_CREDITS 25
#define GEAR_EXTRACTION_CREDITS 25
#define GEAR_OBJECTIVE_CREDITS 25
#define GEAR_CREDIT_LIMIT 1000000UL

/* Append phases: existing idle/deployed/escrow records retain their values and
 * layout. Older readers safely reject an in-flight prepared reservation. */
enum gear_phase { _gear_idle, _gear_deployed, _gear_escrow, _gear_reserved };
enum gear_outcome { _gear_no_outcome, _gear_escaped, _gear_lost };
enum gear_escape_reward { _gear_reward_none, _gear_reward_extraction, _gear_reward_objectives };

struct gear_item
{
	byte id[GEAR_ID_BYTES];
	char map_name[256];
	unsigned long map_checksum;
	boolean recovered;
	struct game_modes_inventory_weapon equipment;
};

/* The two native magazine channels never share rounds. The key binds
 * a stack to the source map, checksum and exact weapon tag. */
struct gear_ammo
{
	byte key[32];
	short rounds[2];
};

struct gear_record
{
	unsigned long generation, credits, extractions, completed_operations;
	short escrow_reward;
	byte owner[GEAR_ID_BYTES], run[GEAR_ID_BYTES], settled_run[GEAR_ID_BYTES];
	short phase, outcome, count, reserved_count, escrow_count;
	short overshields, escrow_overshields, camouflage, escrow_camouflage;
	short grenades[2], reserved_grenades[2], escrow_grenades[2];
	short ammo_count;
	struct gear_ammo ammo[GEAR_CAPACITY];
	struct gear_item items[GEAR_CAPACITY];
	struct gear_item reserved[GAME_MODES_INVENTORY_WEAPONS];
	struct gear_item escrow[GAME_MODES_INVENTORY_WEAPONS];
};

struct gear_session
{
	int descriptor;
	boolean opened, pending, session_only;
	short grenade_room[2]; /* native capacity minus the currently carried count */
	long loadout_unit; /* transient native body filter; NONE preserves legacy selection */
	char path[1024];
	byte run[GEAR_ID_BYTES];
	struct gear_record record;
};

/* Local profiles and verified remote accounts use separate hash domains.
 * Neither a profile path nor an account supplied by a client is a filename. */
void gear_profile_owner(char const *profile_directory, byte owner[GEAR_ID_BYTES]);
void gear_account_owner(byte const account[GEAR_ID_BYTES], byte owner[GEAR_ID_BYTES]);
void gear_session_owner(long player_index, byte owner[GEAR_ID_BYTES]);
boolean gear_open_session(struct gear_session *session, byte const owner[GEAR_ID_BYTES]);
boolean gear_open(struct gear_session *session, byte const owner[GEAR_ID_BYTES]);
void gear_close(struct gear_session *session);
/* Read selected gear before reserving it. Default is exact-cache admission;
 * optional game.shared_gear resolves compatible paths/quantities against the
 * current native cache. An optional transient native body filter also applies
 * to selection and reservation. Incompatible items stay safely in the stash.
 * FALSE leaves the idle stash behind; a prepared/deployed run always returns
 * its existing reservation, even if the next gesture changes. */
boolean gear_loadout(struct gear_session *session, struct game_modes_inventory *inventory, boolean bring_stash);
boolean gear_loadout_limited(struct gear_session *session, struct game_modes_inventory *inventory, boolean bring_stash, short weapon_limit);
/* Read-only admission for a stored item. Unavailable gear remains inspectable
 * and explicitly discardable; this does not make it deployable. */
boolean gear_item_available(struct gear_session const *session, struct gear_item const *item);
/* Rotate compatible gear from the selected loadout slot onward. Slot one
 * preserves the lead weapon. Stash order remains the durable choice. */
/* Hub transactions use the same record and preserve exact native item identity.
 * Transfer functions accept a committed or published write so the paired
 * native inventory change happens exactly once; later actions flush first. */
boolean gear_ready_at_hub(struct gear_session *session);
struct gear_ammo const *gear_ammo_find(struct gear_record const *record, short index);
long gear_ammo_balance(struct gear_record const *record, short index);
boolean gear_transfer_ammo(struct gear_session *session, short index, unsigned long generation,
	short const limits[2], boolean deposit);
boolean gear_can_spend_credits(struct gear_session *session, unsigned long amount);
boolean gear_spend_credits(struct gear_session *session, unsigned long amount);
boolean gear_transfer_powerup(struct gear_session *session, boolean camouflage, short bank_delta);
boolean gear_select_weapon(struct gear_session *session, short index, short slot);
/* Sell the exact recovered item that was quoted. Its removal and credit award
 * publish in a single replacement. A stale quote cannot sell a replacement. */
boolean gear_sell_weapon(struct gear_session *session, byte const id[GEAR_ID_BYTES],
	unsigned long generation);
boolean gear_deposit(struct gear_session *session, struct game_modes_inventory const *inventory,
	long const objects[GAME_MODES_INVENTORY_WEAPONS]);
boolean gear_deposit_with_powerups(struct gear_session *session, struct game_modes_inventory const *inventory,
	long const objects[GAME_MODES_INVENTORY_WEAPONS], short overshields, short camouflage);
boolean gear_withdraw(struct gear_session *session, short index, short grenade_type,
	long object_index);
boolean gear_cycle_loadout(struct gear_session *session, short slot);
/* Host UI preview, valid only until the next bank operation. */
struct gear_item const *gear_loadout_choice(struct gear_session *session);
/* Discard only the confirmed owned idle-stash item at the previewed generation.
 * Retrying a published deletion confirms it without removing another item. */
boolean gear_discard(struct gear_session *session, byte const id[GEAR_ID_BYTES], unsigned long generation);
/* Prepare the chosen pair before any grant. This unissued phase refunds on
 * reopen; only confirmed native deployments acquire the normal loss policy. */
/* FALSE leaves stored weapons/grenades banked. A prepared run's existing
 * reservation stays authoritative if the player's choice changes on retry. */
boolean gear_reserve(struct gear_session *session, boolean bring_stash);
boolean gear_reserve_limited(struct gear_session *session, boolean bring_stash, short weapon_limit);
/* Confirm after the native grant, before any input/simulation can use it.
 * A published intent is authoritative even if its flush still needs retry. */
boolean gear_confirm_deployment(struct gear_session *session);
boolean gear_cancel_reservation(struct gear_session *session);
boolean gear_lose(struct gear_session *session);
/* Persist the live return in escrow before consuming its world objects;
 * finish then banks it exactly once. A published escrow may need a flush
 * retry even when prepare returns FALSE: inspect record.phase. */
boolean gear_prepare_escape(struct gear_session *session, struct game_modes_inventory const *inventory,
	long const object_indices[GAME_MODES_INVENTORY_WEAPONS]);
boolean gear_prepare_escape_with_powerups(struct gear_session *session, struct game_modes_inventory const *inventory,
	long const object_indices[GAME_MODES_INVENTORY_WEAPONS], short overshields, short camouflage,
	enum gear_escape_reward reward);
boolean gear_finish_escape(struct gear_session *session);
void gear_track_reserved(struct gear_session const *session,
	long const object_indices[GAME_MODES_INVENTORY_WEAPONS]);
void gear_world_reset(void);

#endif
