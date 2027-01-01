/* OpenCE 775d10d213 (biu788), c21647a797 and 47bcead151 (chestahh),
 * AGPL-3.0-or-later. Exercise native join selection and the shared seat check. */
#include "harness.h"
#include "enums.inc"

#define HALO_GAME_BROWSER 1
#define MAXIMUM_NETWORK_ADVERTISED_GAMES 2
#define IPV4_LOOPBACK_ADDRESS 0x7f000001
#define IPV4_ADDRESS_LENGTH 4
#define vehicle_hijack_enemies_aboard_allowed(u,v,s) FALSE
#define network_game_port_enemy_vehicle_entry network_game_client_enemy_vehicle_entry
#define csmemcpy memcpy
#define network_event(...) ((void)0)
#define network_connection_connect(...) TRUE
#define network_connection_keep_alive(...) ((void)0)
#define player_link_join_reset() ((void)0)
#define p2p_joining_host(...) ((void)0)
#define display_error_when_main_menu_loaded(...) ((void)0)
typedef unsigned short word;
enum { _network_game_client_state_joining, _network_game_client_state_ingame };
struct network_advertised_game { int valid; long update_time; struct { byte data[8]; } xnaddr; };
struct network_join_parameters { int token; };
struct transport_address { struct { unsigned long long_words[1]; } address; int address_length, port; };
static struct transport_address address;
struct network_game_client {
	struct network_advertised_game available_games[MAXIMUM_NETWORK_ADVERTISED_GAMES];
	struct network_join_parameters join_parameters;
	int join_in_progress, connect_process, connection_attempt_time, state;
	struct { struct { short game_engine_index; } variant; byte cooperative_flags; } game;
};
static struct network_game_client client;
static struct { word version; byte reserved[26]; } network_game_client_advertised_versions[2];
static word network_game_client_enemy_entry_version;
static boolean network_game_client_ce_offer;
static unsigned int network_game_client_joined_version;
static byte network_game_client_joined_delta, network_game_client_joined_host[6];
static boolean network_game_client_joining_with_link, hosting, delta, editor, parked, reserved;
static int maximum = 45, connection = _game_connection_network_client;
static struct network_game_client *global_network_game_client_get(void) { return &client; }
static boolean global_network_game_server_get(void) { return hosting; }
static int network_game_server_local_port(void) { return 5150; }
static int network_game_server_get_game(int server) { return server; }
static int network_game_port_enemy_vehicle_entry_enabled(int game) { return game; }
static long system_milliseconds(void) { return 9000; }
static int delta_legacy_announce(void) { return 45; }
static int delta_legacy_minimum(void) { return 11; }
static int delta_legacy_maximum(void) { return maximum; }
static int delta_peer_advertised_host_wire(const byte *p, int n) { return 0; }
static int delta_peer_advertised_speaks_delta(const byte *p, int n) { return delta; }
static short game_connection(void) { return connection; }
static boolean game_engine_running(void) { return TRUE; }
static boolean game_in_editor(void) { return editor; }

struct object_data { short type, owner_team_index; long first_child_object_index, next_object_index; };
struct object_datum { struct object_data object; };
struct unit_datum { struct object_data object; struct { long player_index; short parent_seat_index; } unit; };
enum { player, vehicle, occupant };
static struct unit_datum units[] = {
	{{_object_type_biped, 0, NONE, NONE}, {0, NONE}},
	{{_object_type_vehicle, 1, occupant, NONE}, {NONE, NONE}},
	{{_object_type_biped, 1, NONE, NONE}, {1, 0}},
};
static struct unit_datum *unit_get(long index) { return &units[index]; }
static struct object_datum *object_get(long index)
{
	static struct object_datum object;
	object.object = units[index].object;
	return &object;
}
static boolean game_team_is_enemy(short team, short other) { return team != other; }
static boolean game_engine_object_parked_for_unit(long index, short type, long unit) { return parked; }
static boolean extraction_transport_can_board(long unit, long target, short seat) { return !reserved; }
static boolean extraction_transport_allows_inactive_attachment(long target, struct unit_datum *child) { return FALSE; }

enum { _delta_peer_protocol_opence = 2 };
#include "under_test.inc"

static void mark(byte *raw)
{
	struct { byte reserved[26]; } advertisement;
	memcpy(advertisement.reserved, raw, 26);
	#include "marker.inc"
	memcpy(raw, advertisement.reserved, 26);
}

static word join_word(struct network_advertised_game *game, word listed, byte flags)
{
	struct network_join_parameters join = {0};
	struct { word network_version; } join_game_request;
	unsigned int version;
	network_game_client_advertised_versions[1].version = listed;
	network_game_client_advertised_versions[1].reserved[2] = flags;
	CHECK(network_game_client_initiate_join_game(&client, game, &join, &address), "join failed");
	version = network_game_client_joined_version;
	#include "word.inc"
	return join_game_request.network_version;
}

int main(void)
{
	struct network_advertised_game *game = &client.available_games[1], invite = {0};
	const byte offered = 0x19;
	byte *raw = network_game_client_advertised_versions[1].reserved;
	long seated = NONE;
	game->valid = TRUE;
	game->update_time = 8999;
	for (int extra = 0; extra < 8; extra += 2) {
		raw[0] = 45;
		raw[2] = 1 | extra;
		delta_peer_opence_offer(raw, 0);
		CHECK(raw[2] == (1 | extra), "auto advertised OpenCE");
		delta_peer_opence_offer(raw, _delta_peer_protocol_opence);
		mark(raw);
		CHECK(raw[2] == (0x29 | extra) && !raw[14], "mixed OpenCE and private flags");
		CHECK(join_word(game, 45, raw[2]) == 0x902d, "OpenCE host round trip");
	}
	raw[0] = 44;
	raw[2] = 1;
	delta_peer_opence_offer(raw, _delta_peer_protocol_opence);
	CHECK(raw[2] == 1, "44 MCC collision");
	raw[0] = 0;
	CHECK(join_word(game, 44, 1) == 44, "legacy 44 changed");
	CHECK(join_word(game, 45, 7) == 45, "dedicated or in progress is not enough");
	CHECK(join_word(game, 45, 0x18) == 45, "lockstep got the capability");
	CHECK(join_word(game, 44, 0x09) == 44, "ambiguous MCC capability bit");
	CHECK(join_word(game, 45, 0x09) == 0x802d, "45 capability without preview");
	CHECK(join_word(game, 45, 0x0f) == 0x802d, "45 dedicated in progress without preview");
	delta = TRUE;
	CHECK(join_word(game, 45, 0x09) == 45, "plain Delta host is not OpenCE");
	delta = FALSE;
	CHECK(join_word(game, 45, 0x11) == 45, "preview alone");
	CHECK(join_word(game, 45, 0x59) == 45, "unknown protocol flag");
	CHECK(join_word(game, 45, 0x39) == 0x902d, "CE host with preview");
	CHECK(!network_game_client_ce_vehicle_placement(), "offer alone changed placement");
	client.game.cooperative_flags = 0x20;
	CHECK(network_game_client_ce_vehicle_placement(), "host round grant lost during load");
	network_game_client_joining_with_link = TRUE;
	CHECK(join_word(&invite, 0, 0) == 0x902d, "same-host retry lost CE support");
	network_game_client_joining_with_link = FALSE;
	CHECK(join_word(game, 45, 0x29) == 0x902d, "CE without lobby preview");
	CHECK(join_word(game, 45, 0x09) == 0x802d && !network_game_client_ce_vehicle_placement(),
		"unnegotiated round flag changed placements");
	CHECK(join_word(game, 44, 0x29) == 44, "ambiguous legacy flag");
	CHECK(join_word(game, 45, 0x21) == 45, "missing feature capability");
	client.game.cooperative_flags = 0;
	raw[4] = 65;
	CHECK(join_word(game, 45, 0x09) == 45, "MCC without preview");
	CHECK(join_word(game, 45, offered) == 45, "MCC version marker");
	memcpy(raw + 4, "chupa-", 6);
	CHECK(join_word(game, 45, offered) == 45, "old Delta layout");
	memset(raw + 4, 0, 6);
	raw[25] = 1;
	CHECK(join_word(game, 45, offered) == 45, "foreign protocol tail");
	raw[25] = 0;
	CHECK(join_word(game, 43, offered) == 45, "old version got the capability");
	CHECK(join_word(game, 46, offered) == 45, "bypassed version admission");
	maximum = 46;
	CHECK(join_word(game, 46, offered | 0x06) == 0x802d, "dedicated in-progress feature join");
	maximum = 45;
	hosting = TRUE;
	CHECK(join_word(game, 45, offered) == 45, "local host changed");
	address.address.long_words[0] = IPV4_LOOPBACK_ADDRESS;
	address.address_length = IPV4_ADDRESS_LENGTH;
	address.port = 5151;
	CHECK(join_word(&invite, 45, offered) == 45, "unrelated loopback port");
	address.port = 5150;
	CHECK(join_word(&invite, 0, 0) == 0x802d, "the hosting process must be able to join");
	hosting = FALSE;
	CHECK(join_word(&invite, 45, offered) == 45, "loopback without an active host");
	raw[2] = 1;
	raw[13] = 'x';
	mark(raw);
	CHECK(raw[14] == 0 && raw[13] == 'x', "unterminated old wire was overwritten");
	raw[13] = 0;
	raw[15] = 'x';
	mark(raw);
	CHECK(raw[14] == 0 && raw[15] == 'x', "existing extension was overwritten");
	raw[15] = 0;
	mark(raw);
	CHECK(join_word(game, 44, 1) == 0x802d && raw[14] == 'F' && raw[15] == 'R' && raw[16] == 1,
		"Forerunner 44 feature host");
	CHECK(join_word(game, 45, 0x21) == 45, "Halo 2 marker collision");
	CHECK(join_word(game, 45, offered) == 45, "mixed preview and Forerunner");
	raw[16] = 2;
	CHECK(join_word(game, 45, 1) == 45, "unknown Forerunner feature");
	raw[16] = 0;
	raw[14] = raw[15] = 0;
	delta = TRUE;
	CHECK(join_word(game, 45, offered) == 45, "Delta features changed");
	raw[2] = 7;
	memcpy(raw + 4, "chupa-32a", 10);
	memcpy(raw + 17, "DL1234567", 9);
	mark(raw);
	CHECK(join_word(game, 45, 7) == 0x802d && network_game_client_joined_delta &&
		!memcmp(raw + 4, "chupa-32a", 10) && !memcmp(raw + 17, "DL1234567", 9),
		"Delta negotiation lost or aliased");
	network_game_client_joining_with_link = TRUE;
	CHECK(join_word(&invite, 0, 0) == 0x802d && network_game_client_joined_delta, "Delta pass retry");
	network_game_client_joining_with_link = FALSE;
	memset(raw + 4, 0, 22);
	delta = FALSE;
	game->update_time = 0;
	CHECK(join_word(game, 45, offered) == 45, "expired advertisement");
	game->update_time = 8999;
	CHECK(join_word(game, 45, offered) == 0x802d, "enemy entry not offered");
	CHECK(join_word(game, 44, offered) == 0x802d && network_game_client_joined_version == 44,
		"rotation support changed advertised layout");
	network_game_client_joining_with_link = TRUE;
	CHECK(join_word(&invite, 0, 0) == 0x802d && network_game_client_joined_version == 44, "link retry");
	network_game_client_joining_with_link = FALSE;
	client.game.variant.game_engine_index = game_engine_slayer;
	client.game.cooperative_flags = 0x10;
	CHECK(!unit_can_enter_seat(player, vehicle, 1, NULL), "waiting for admission");
	client.state = _network_game_client_state_ingame;
	CHECK(unit_can_enter_seat(player, vehicle, 1, &seated) && seated == NONE, "empty enemy seat");
	CHECK(!unit_can_enter_seat(player, vehicle, 0, &seated) && seated == occupant, "occupied seat");
	parked = TRUE;
	CHECK(!unit_can_enter_seat(player, vehicle, 1, NULL), "parked region");
	parked = FALSE;
	reserved = TRUE;
	CHECK(!unit_can_enter_seat(player, vehicle, 1, NULL), "reserved pilot");
	reserved = FALSE;
	units[vehicle].object.type = _object_type_biped;
	CHECK(!unit_can_enter_seat(player, vehicle, 1, NULL), "biped seat");
	units[vehicle].object.type = _object_type_vehicle;
	client.game.cooperative_flags = 0x08;
	CHECK(!unit_can_enter_seat(player, vehicle, 1, NULL), "rotation disabled entry but kept riding");
	client.game.cooperative_flags = 0x10;
	client.game.variant.game_engine_index = game_engine_none;
	CHECK(!unit_can_enter_seat(player, vehicle, 1, NULL), "campaign");
	client.game.variant.game_engine_index = game_engine_slayer;
	editor = TRUE;
	CHECK(!unit_can_enter_seat(player, vehicle, 1, NULL), "editor");
	editor = FALSE;
	connection = _game_connection_network_server;
	CHECK(!unit_can_enter_seat(player, vehicle, 1, NULL), "authority");
	connection = _game_connection_network_client;
	CHECK(join_word(&invite, 45, offered) == 45, "invite inherited stale capabilities");
	client.state = _network_game_client_state_ingame;
	CHECK(!unit_can_enter_seat(player, vehicle, 1, NULL), "unnegotiated bit");
	units[occupant].object.owner_team_index = 0;
	CHECK(unit_can_enter_seat(player, vehicle, 1, NULL), "ordinary ally seat");
	return 0;
}
