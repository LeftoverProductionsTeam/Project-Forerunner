/* Host half of the OpenCE enemy-entry negotiation. Real admission, slot
 * replacement and pending drop code. No sockets, addresses or game files. */
#include "harness.h"
#include "enums.inc"

#define MAXIMUM_NETWORK_MACHINE_COUNT 4
#define VALID_INDEX(n, count) ((unsigned long)(n) < (count))
#define csmemset memset
#define network_event(...) ((void)0)
enum { _kick_none, _kick_rejoinable, _kick_kept_out };
enum { _network_game_server_state_pregame, _network_game_server_state_ingame };
enum { _rejection_code_version_too_old = 7 };
struct network_connection { int id; };
enum {game_engine_slayer=1,game_engine_ctf,game_engine_king,game_engine_oddball,_map_family_custom_edition=8};
#define map_family_parse(n,a,b) (n[0])
#ifndef SET_FLAG
#define SET_FLAG(n,b,v) ((n)=(v)?(n)|(1<<(b)):(n)&~(1<<(b)))
#endif
struct network_game { boolean requested; byte cooperative_flags; struct {short game_engine_index;} variant; struct {char name[8];} map; };
struct network_game_server_client_machine {
	long machine_index;
	struct network_connection *connection;
	boolean local, joined;
};
struct network_game_server {
	struct network_game game;
	struct network_game_server_client_machine client_machines[MAXIMUM_NETWORK_MACHINE_COUNT];
	int state, loading;
};
static struct network_game_server host;
static boolean network_game_server_join_marked;
static byte network_game_server_kick_pending[MAXIMUM_NETWORK_MACHINE_COUNT];
static short network_game_server_kick_rejection_codes[MAXIMUM_NETWORK_MACHINE_COUNT];
static short refusal;
static int delta_legacy_announce(void) { return 45; }
static struct network_game_server *global_network_game_server_get(void) { return &host; }
static struct network_game *network_game_server_get_game(struct network_game_server *s) { return &s->game; }
static int network_game_server_get_state(struct network_game_server *s, void *ignored) { return s->state; }
static boolean network_game_server_game_is_loading(struct network_game_server *s) { return s->loading; }
static boolean network_game_port_enemy_vehicle_entry_enabled(struct network_game *game) { return game->requested; }
static void network_game_server_refuse_with(short reason) { refusal = reason; }
static struct network_connection *network_game_server_get_client_connection(struct network_game_server_client_machine *m)
{ return m->connection; }
static struct network_game_server_client_machine *network_game_server_get_client_machine_at_index(
	struct network_game_server *s, long slot) { return &s->client_machines[slot]; }
static boolean network_game_server_client_machine_is_joined_to_game(
	struct network_game_server *s, struct network_game_server_client_machine *m) { return m->joined; }
static boolean network_game_server_client_machine_is_local(
	struct network_game_server *s, struct network_game_server_client_machine *m) { return m->joined && m->local; }

#include "under_test.inc"

int main(void)
{
	struct network_connection connections[5];
	struct network_game_server_client_machine *m = host.client_machines;
	const boolean offer = network_rules_enemy_entry_join(45, 0x802d);
	const boolean plain = network_rules_enemy_entry_join(45, 45);
	int i;
	CHECK(offer && !plain && network_rules_enemy_entry_join(45, 0xc02d) &&
		!network_rules_enemy_entry_join(44, 0xc02d) &&
		!network_rules_enemy_entry_join(45, 0x402d) &&
		!network_rules_enemy_entry_join(45, 0xe02e) &&
		network_rules_enemy_entry_join(45, 0x902d) && !network_rules_enemy_entry_join(44, 0x902d) &&
		!network_rules_enemy_entry_join(45, 0x802e), "invalid enemy entry capability combination");
	for (i = 0; i < 4; ++i) {
		m[i].machine_index = i;
		m[i].connection = connections + i;
	}
	m[0].local = TRUE;
	CHECK(network_game_server_accepts_enemy_entry(&host, m + 1, plain), "legacy lobby");
	host.game.requested = TRUE;
	CHECK(!network_game_server_accepts_enemy_entry(&host, m + 1, plain) &&
		refusal == _rejection_code_version_too_old, "refuse unsupported pregame");
	CHECK(network_game_server_accepts_enemy_entry(&host, m + 2, offer), "feature lobby");
	host.game.requested = FALSE;
	host.game.cooperative_flags = 0x10;
	host.loading = TRUE;
	CHECK(!network_game_server_accepts_enemy_entry(&host, m + 1, plain), "already loading");
	host.loading = FALSE;
	host.state = _network_game_server_state_ingame;
	CHECK(!network_game_server_accepts_enemy_entry(&host, m + 1, plain), "late join used next round");
	CHECK(network_game_server_accepts_enemy_entry(&host, m + 2, offer), "late join with feature");
	host.game.requested = TRUE;
	host.game.cooperative_flags = 0;
	CHECK(network_game_server_accepts_enemy_entry(&host, m + 1, plain), "current round disabled");
	host.state = _network_game_server_state_pregame;
	for (i = 0; i < 3; ++i) {
		m[i].joined = TRUE;
		network_game_server_settings_machine_joined(&host, m + i, i == 2, FALSE);
	}
	CHECK(!network_game_server_enemy_entry_waiting(&host), "disabled rotation");
	host.game.cooperative_flags = 0x10;
	CHECK(network_game_server_enemy_entry_waiting(&host) &&
		network_game_server_kick_pending[1] == _kick_rejoinable &&
		network_game_server_kick_rejection_codes[1] == _rejection_code_version_too_old, "legacy rotation");
	CHECK(!network_game_server_kick_pending[0] && !network_game_server_kick_pending[2] &&
		!network_game_server_kick_pending[3], "local, supported or unjoined dropped");
	network_game_server_kick_pending[1] = _kick_kept_out;
	CHECK(network_game_server_enemy_entry_waiting(&host) &&
		network_game_server_kick_pending[1] == _kick_kept_out, "pending ban downgraded");
	m[1].joined = FALSE;
	CHECK(!network_game_server_enemy_entry_waiting(&host), "held after unsupported client left");
	m[2].connection = connections + 4;
	CHECK(!network_game_server_machine_enemy_entry(2, m + 2), "connection inherited an old feature");
	network_game_server_settings_machine_joined(&host, m + 2, TRUE, FALSE);
	CHECK(network_game_server_machine_enemy_entry(2, m + 2), "feature rejoin");
	network_game_server_settings_machine_joined(&host, m + 2, FALSE, FALSE);
	CHECK(!network_game_server_machine_enemy_entry(2, m + 2), "reused connection kept permission");
	host.game.variant.game_engine_index = game_engine_slayer;
	host.game.map.name[0] = _map_family_custom_edition;
	network_game_server_settings_machine_joined(&host,m+2,TRUE,TRUE);
	network_game_server_ce_vehicles_start(&host);
	CHECK(host.game.cooperative_flags==0x30,"compatible lobby");
	host.loading=1;
	CHECK(!network_game_server_accepts_ce_vehicles(&host,m+1,FALSE),"legacy during load");
	host.state=_network_game_server_state_ingame;
	host.loading=0;
	CHECK(!network_game_server_accepts_ce_vehicles(&host,m+1,FALSE),"legacy late join");
	CHECK(network_game_server_accepts_ce_vehicles(&host,m+1,TRUE),"compatible late join");
	host.state=_network_game_server_state_pregame;
	CHECK(network_game_server_accepts_ce_vehicles(&host,m+1,FALSE),"mixed next lobby");
	m[1].joined=TRUE;
	network_game_server_settings_machine_joined(&host,m+1,TRUE,FALSE);
	network_game_server_ce_vehicles_start(&host);
	CHECK(host.game.cooperative_flags==0x10,"mixed fallback");
	m[1].joined=FALSE;
	m[2].connection=connections+2;
	network_game_server_ce_vehicles_start(&host);
	CHECK(host.game.cooperative_flags==0x10,"recycled slot");
	m[2].joined=FALSE;
	network_game_server_ce_vehicles_start(&host);
	CHECK(host.game.cooperative_flags==0x10,"empty lobby");
	return 0;
}
