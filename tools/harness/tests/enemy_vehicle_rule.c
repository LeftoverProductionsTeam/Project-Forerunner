/* OpenCE 775d10d213 and ChupathingyCE e0f135435a: saved variant bit 7
 * is a preference. Network gameplay follows the host's round bit 4. */
#include "harness.h"
#include "enums.inc"

#define HALO_GAME_BROWSER 1
#define SET_FLAG(f, b, v) ((v) ? ((f) |= (unsigned)FLAG(b)) : ((f) &= (unsigned)~FLAG(b)))
struct game_variant { short game_engine_index; struct { unsigned long flags; } universal_variant; };
struct network_game { struct game_variant variant; byte cooperative_flags; };
struct network_game_client { short state; struct network_game game; };

static struct game_variant local;
static struct network_game host, *current = &host;
static struct network_game_client client;
static short connection = _game_connection_network_server;
static boolean running = TRUE, editor, dedicated, override_gametype, host_preference;
static unsigned short network_game_client_enemy_entry_version;
static int config_reads;

static boolean config_boolean(char const *name)
{
	++config_reads;
	if (!strcmp(name, "server.enemy_vehicle_entry_override_gametype"))
		return override_gametype;
	CHECK(!strcmp(name, "server.enemy_vehicle_entry"), "unexpected setting %s", name);
	return host_preference;
}
static boolean halo_server_mode(void) { return dedicated; }
static boolean game_engine_running(void) { return running; }
static boolean game_in_editor(void) { return editor; }
static short game_connection(void) { return connection; }
static struct game_variant *game_engine_get_variant(void) { return &local; }
static struct network_game *network_game_get_game(void) { return current; }
static struct network_game_client *global_network_game_client_get(void) { return &client; }
static boolean global_network_game_server_get(void) { return connection == _game_connection_network_server; }

#include "under_test.inc"

int main(int argc, char **argv)
{
	char const *case_name = argc > 1 ? argv[1] : "";
	unsigned const saved = FLAG(_game_variant_enemy_vehicle_entry_bit);
	byte const round = FLAG(_network_game_enemy_vehicle_entry_bit);

	CHECK(saved == 0x80 && round == 0x10, "enemy entry bits changed on disk or wire");
	host.variant.game_engine_index = game_engine_slayer;
	CASE("host-rounds")
	{
		int row;
		for (row = 0; row < 16; ++row)
		{
			boolean variant = TEST_FLAG(row, 0);
			boolean expected = (row & 12) == 12 ? TEST_FLAG(row, 1) : variant;
			dedicated = TEST_FLAG(row, 3);
			override_gametype = TEST_FLAG(row, 2);
			host_preference = TEST_FLAG(row, 1);
			host.variant.universal_variant.flags = 0x7f | (variant ? saved : 0);
			host.cooperative_flags = 0xef | (expected ? 0 : round);
			CHECK(network_game_port_enemy_vehicle_entry_enabled(&host) == expected, "host selection %d", row);
			network_game_port_enemy_vehicle_entry_start(&host);
			CHECK(host.cooperative_flags == (0xef | (expected ? round : 0)), "flags at start %d", row);
			CHECK(host.variant.universal_variant.flags == (0x7f | (variant ? saved : 0)), "saved rule changed %d", row);

			/* Both possible sources change before restart. Neither may affect the running game. */
			host.variant.universal_variant.flags ^= saved;
			host_preference = !host_preference;
			config_reads = 0;
			CHECK(network_game_port_enemy_vehicle_entry() == expected && !config_reads, "live rule changed %d", row);
			network_game_port_enemy_vehicle_entry_start(&host);
			CHECK(host.cooperative_flags == (0xef | (expected ? 0 : round)), "stale flags on restart %d", row);
			CHECK(network_game_port_enemy_vehicle_entry() == !expected, "restart rule %d", row);
		}
		return 0;
	}
	CASE("excluded")
	{
		dedicated = override_gametype = host_preference = TRUE;
		host.variant.game_engine_index = game_engine_none;
		host.variant.universal_variant.flags = saved;
		host.cooperative_flags = 0xff;
		CHECK(!network_game_port_enemy_vehicle_entry_enabled(NULL), "absent game accepted override");
		CHECK(!network_game_port_enemy_vehicle_entry(), "co-op inherited stale round permission");
		network_game_port_enemy_vehicle_entry_start(&host);
		CHECK(host.cooperative_flags == 0xef && !config_reads, "co-op inherited dedicated override");
		host.variant.game_engine_index = game_engine_slayer;
		host.cooperative_flags |= round;
		editor = TRUE;
		CHECK(!network_game_port_enemy_vehicle_entry(), "editor accepted round permission");
		editor = FALSE;
		running = FALSE;
		CHECK(!network_game_port_enemy_vehicle_entry(), "inactive engine accepted round permission");
		running = TRUE;
		current = NULL;
		CHECK(!network_game_port_enemy_vehicle_entry(), "missing server game accepted permission");
		current = &host;
		connection = _game_connection_film_playback;
		CHECK(!network_game_port_enemy_vehicle_entry(), "film inherited host permission");
		connection = NONE;
		CHECK(!network_game_port_enemy_vehicle_entry(), "missing connection inherited host permission");
		return 0;
	}
	CASE("local-client")
	{
		connection = _game_connection_local;
		local.game_engine_index = game_engine_ctf;
		host.cooperative_flags = round;
		CHECK(!network_game_port_enemy_vehicle_entry(), "local ignored disabled variant");
		local.universal_variant.flags = saved;
		host.cooperative_flags = 0;
		CHECK(network_game_port_enemy_vehicle_entry(), "local ignored enabled variant");
		local.game_engine_index = game_engine_none;
		CHECK(!network_game_port_enemy_vehicle_entry(), "local campaign inherited local match rule");

		connection = _game_connection_network_client;
		client.game.variant.game_engine_index = game_engine_ctf;
		client.state = _network_game_client_state_ingame;
		client.game.cooperative_flags = round;
		CHECK(!network_game_port_enemy_vehicle_entry(), "client trusted an unnegotiated host");
		network_game_client_enemy_entry_version = 45;
		CHECK(network_game_port_enemy_vehicle_entry(), "client missed authoritative permission");
		client.game.variant.universal_variant.flags = saved;
		client.game.cooperative_flags = 0;
		CHECK(!network_game_port_enemy_vehicle_entry(), "client used variant over round decision");
		client.game.cooperative_flags = round;
		client.game.variant.game_engine_index = game_engine_none;
		CHECK(!network_game_port_enemy_vehicle_entry(), "client co-op inherited permission");
		CHECK(!config_reads, "local or client read server configuration");
		return 0;
	}
	return 2;
}
