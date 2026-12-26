/* Shared by desktop Spark discovery and map receipt admission.
 * Cache format and regional pool requirements have additional validation
 * in ui_map_list.c. Runtime tools such as Forge are not cache requirements. */
#ifndef HALO_SPARK_MAP_FEATURES_H
#define HALO_SPARK_MAP_FEATURES_H

#define SPARK_SCRIPTED_NAV_POINTS "hud.scripted_nav_64.v1"
#define SPARK_INFECTION_OBJECTIVES "mode.infection_objectives.v1"
#define SPARK_SURVIVAL_SCORE "mode.survival_score.v1"
#define SPARK_CONQUEST_AWARDS "mode.conquest_awards.v1"
#define SPARK_FIREFIGHT_AIRLIFT "campaign.firefight_airlift.v1"
#define SPARK_FIREFIGHT_OBJECTIVES "campaign.firefight_objectives.v1"
#define SPARK_CONQUEST_LOCKS "mode.conquest_locks.v1"
#define SPARK_CONQUEST_PROGRESS "mode.conquest_progress.v1"
#define SPARK_CONQUEST_OUTPUTS "mode.conquest_outputs.v1"

static struct
{
	char const *name;
	int extraction_only, campaign_only;
} const spark_map_features[] = {
#if defined(_WIN64) && HALO_MCC && defined(HALO_GAME_BROWSER) && !defined(HALO_SERVER)
	{ "mode.identity.v1", 0, 0 },
	{ SPARK_SCRIPTED_NAV_POINTS, 0, 0 },
	{ SPARK_CONQUEST_OUTPUTS, 0, 0 },
	{ SPARK_CONQUEST_PROGRESS, 0, 0 },
	{ SPARK_CONQUEST_LOCKS, 0, 0 },
	{ SPARK_CONQUEST_AWARDS, 0, 0 },
	{ SPARK_SURVIVAL_SCORE, 0, 0 },
	{ SPARK_INFECTION_OBJECTIVES, 0, 0 },
	{ SPARK_FIREFIGHT_OBJECTIVES, 0, 1 },
	{ SPARK_FIREFIGHT_AIRLIFT, 0, 1 },
#endif
	{ "extraction.squad_objectives.v1", 1, 0 },
	{ "extraction.squad_begin.v1", 1, 0 },
	{ "extraction.squad_notices.v1", 1, 0 },
	{ "extraction.squad_radio.v1", 1, 0 },
	{ "extraction.faction_landing_zones.v1", 1, 0 },
	{ "extraction.pelican_return_pad.v1", 1, 0 },
	{ "extraction.hover_transfer.v1", 1, 0 },
	{ "extraction.home_hover_transfer.v1", 1, 0 },
	{ "extraction.hq_arrival.v1", 1, 0 },
	{ "extraction.mission_text.v1", 1, 0 },
	{ "character.biped_hands.v1", 0, 0 },
	{ "campaign.allied_weapon_exchange.v1", 0, 1 },
#ifdef HALO_OPENXR
	{ "vr.weapon_reload_marker.v1", 0, 0 },
	{ "vr.holster_socket.v1", 0, 0 },
	{ "vr.support_grip.v1", 0, 0 },
	{ "vr.world_grip.v1", 0, 0 },
#endif
};

#endif
