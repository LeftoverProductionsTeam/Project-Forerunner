/* Local cosmetics use the player's service record. Multiplayer kills
 * come exclusively from game_stats.c's completed match report.
 * SPDX-License-Identifier: AGPL-3.0-or-later */
#include "cseries.h"
#include "armor.h"
#ifdef FORERUNNER_ARMOR
#include "cseries/errors.h"
#include "memory/data.h"
#include "game/game.h"
#include "game/players.h"
#include "interface/player_ui.h"
#include "interface/hud_messaging.h"
#include "saved games/player_profile.h"
#include "stubbs_mode.h"
#include "../src/port_config.h"
#include "../src/service_record.h"
#include <string.h>
#include <stdio.h>

void platform_log(char const *format, ...);
void platform_translate_path(const char *xbox_path, char *host_path, unsigned long host_path_size);
struct armor_progress
{
	long player, covenant, multiplayer, pending;
	char path[1024];
};
static struct armor_progress profiles[MAXIMUM_NUMBER_OF_LOCAL_PLAYERS];

short armor_rank(short local, long player)
{
	if (!VALID_INDEX(local, NUMBEROF(profiles)) || player == NONE ||
		profiles[local].player != player || !profiles[local].path[0]) return 0;
	return (short)service_record_armor_level(profiles[local].covenant, profiles[local].multiplayer);
}

/* Merge at profile or level exit. Never save from the damage or draw loop. */
static boolean armor_save(struct armor_progress *p)
{
	struct service_record record;
	if (!p->pending) return TRUE;
	if (!service_record_load(p->path, &record)) return FALSE;
	record.covenant_kills += MIN(p->pending, SERVICE_RECORD_MAXIMUM_COUNT - record.covenant_kills);
	if (!service_record_save(p->path, &record)) return FALSE;
	p->pending = 0;
	return TRUE;
}

void armor_bind(short local, long player)
{
	struct armor_progress *p;
	struct service_record record;
	char directory[512], root[1024];
	long profile;
	if (!VALID_INDEX(local, NUMBEROF(profiles))) return;
	p = &profiles[local];
	if (!armor_save(p))
	{
		p->player = NONE;
		error(_error_log, "Armor: service record unavailable. Retaining unsaved kills for retry.");
		return;
	}
	memset(p, 0, sizeof(*p));
	p->player = NONE;
	if (player == NONE || stubbs_mode_active()) return;
	profile = player_ui_get_active_player_profile_index(local);
	if (profile == NONE && !local) profile = player_ui_get_player1_last_used_profile_index();
	if (profile == NONE || !player_profile_get_enclosing_directory_path(profile, directory))
	{
		if (config_string("debug.network_test")[0]) platform_log("Armor: local %d has no active profile", local);
		return;
	}
	platform_translate_path(directory, root, sizeof(root));
	if (!root[0] || snprintf(p->path, sizeof(p->path), "%s%s%s", root,
		root[strlen(root)-1] == '/' || root[strlen(root)-1] == '\\' ? "" : "/",
		SERVICE_RECORD_FILE_NAME) >= (int)sizeof(p->path) || !service_record_load(p->path, &record))
	{
		if (config_string("debug.network_test")[0]) platform_log("Armor: cannot read local %d service record", local);
		return;
	}
	p->player = player;
	p->covenant = record.covenant_kills;
	p->multiplayer = record.kills;
	if (config_string("debug.network_test")[0])
		platform_log("Armor: local %d loaded %ld Covenant, %ld multiplayer, tier %d", local,
			p->covenant, p->multiplayer, armor_rank(local, player));
}

void armor_leave(void)
{
	short i;
	armor_geometry_reset();
	for (i = 0; i < NUMBEROF(profiles); ++i) armor_bind(i, NONE);
}

short armor_choice(short rank, short slot)
{
	static char const *const names[] = { "display.armor_finish", "display.armor_helmet",
		"display.armor_shoulders", "display.armor_chest" };
	static short selected[NUMBEROF(names)];
	static unsigned long revision = (unsigned long)-1;
	unsigned long now;
	if (!rank || !VALID_INDEX(slot, NUMBEROF(names))) return 0;
	now = config_changes();
	if (now != revision)
	{
		short i;
		for (i = 0; i < NUMBEROF(names); ++i)
		{
			char const *v = config_string(names[i]);
			selected[i] = !strcmp(v, "scout") ? 1 : !strcmp(v, "recon") ? 2 : !strcmp(v, "commando") ? 3 : 0;
		}
		revision = now;
	}
	return selected[slot] <= rank ? selected[slot] : 0;
}

void armor_covenant_kill(long player)
{
	struct player_datum const *who = player == NONE ? NULL : player_try_and_get(player);
	struct armor_progress *p;
	short local, before, after;
	if (game_connection() == _game_connection_film_playback || !who || who->quit_out_of_game ||
		!VALID_INDEX(who->local_player_index, NUMBEROF(profiles))) return;
	local = who->local_player_index;
	p = &profiles[local];
	if (p->player != player || !p->path[0] || p->covenant >= SERVICE_RECORD_MAXIMUM_COUNT) return;
	before = armor_rank(local, player);
	++p->pending;
	++p->covenant;
	after = armor_rank(local, player);
	if (after > before)
	{
		static char const *const notices[] = { "", "Armor unlocked | Scout", "Armor unlocked | Recon", "Armor unlocked | Commando" };
		hud_print_notice(local, notices[after]);
	}
}
#endif
