/* Adapted for native CE from Milenko and ChupathingyCE contributors, GPL-3.0.
 * https://github.com/ChupathingyCE/chupathingyce/tree/a2010d3263cec19f5c69e2a6875fb2f82185fc86
 * port/common/server/host/server_matchmaking.c and port/linux/host/server_matchmaking.h
 * See THIRD_PARTY_NOTICES.md. No donated hosting, veto or bot-fill advertisement. */
#if defined(HALO_SERVER) && defined(HALO_GAME_BROWSER)
#include "cseries.h"
#include "cseries/errors.h"
#include "game/game.h"
#include "game/game_engine.h"
#include "game/players.h"
#include "memory/data.h"
#include "networking/network_game_globals.h"
#include "networking/network_game_manager.h"
#include "networking/network_game_protocol.h"
#include "networking/network_server_manager.h"
#include "dedicated.h"
#include "server_admin.h"
#include "server_matchmaking.h"
#include "server_moderation.h"

/* (cseries_windows.c's: the game's clock, in milliseconds) */
unsigned long system_milliseconds(void);

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "../../../../server/src/server_link.h"
#include "mpbots.h"
#include <stdarg.h>
int delta_peer_game_machine_match_ticket(int machine_index, unsigned char *ticket, unsigned int *serial);
int delta_peer_game_machine_verified_account(int machine_index, unsigned char *account);
void p2p_new_match_invite(void);
/* (network_server_manager_internal.h's) */
word network_game_server_get_state(struct network_game_server *server, short *state_data);
struct network_game *network_game_server_get_game(struct network_game_server *server);
boolean network_game_server_lobby_is_open(struct network_game_server *server);
boolean network_game_server_game_is_loading(struct network_game_server *server);
/* (internet play's, port/linux/src/p2p.c) */
int p2p_hosting_invite(char *text, int size);
/* (port/linux/game/chat.h) */
int chat_host_notice(int machine_index, char const *text);
void platform_log(char const *format, ...);
boolean network_game_server_send_game_data_pregame(struct network_game_server *server);

/* ---------- constants */

enum
{
	/* a machine with no ticket this long after it joined is dropped (while
	the match waits for its players; while it is played, a machine that
	joins has PLAYING_TICKET_WAIT: Delta Peer says hello only once the game
	took the machine, so the ticket comes a moment after it) */
	TICKET_WAIT_MILLISECONDS = CONTROL_LINK_MATCH_TICKET_WAIT,
	PLAYING_TICKET_WAIT_MILLISECONDS = CONTROL_LINK_MATCH_PLAYING_WAIT,
	/* a profile's good ticket waits this long for its machine to be
	verified as that account (well past Delta Peer's proof gap,
	DELTA_PEER_IDENTITY_PROOF_GAP, 10 s: a proof lost on the way is sent
	again in time) */
	IDENTITY_WAIT_MILLISECONDS = CONTROL_LINK_MATCH_IDENTITY_WAIT,
	/* a machine dropped before in this match for no ticket or no proof,
	back again: this long for its ticket, not the whole wait */
	REFUSED_TICKET_WAIT_MILLISECONDS = CONTROL_LINK_MATCH_REFUSED_WAIT,
	/* a machine without a ticket while the game is full and reserved places
	are still open (a match player may be shut out by it): this long, enough
	for Delta Peer's hello and the ticket */
	FULL_TICKET_WAIT_MILLISECONDS = CONTROL_LINK_MATCH_FULL_WAIT,
	/* a profile's ticket from a machine dropped before in this match for
	no ticket or no proof: this long for the proof (just past one proof
	gap), not IDENTITY_WAIT */
	REFUSED_IDENTITY_WAIT_MILLISECONDS = CONTROL_LINK_MATCH_REFUSED_IDENTITY_WAIT,
	/* machines dropped for no ticket or no proof, remembered in a match (each
	by up to MACHINE_MARKS marks) */
	MAXIMUM_REFUSED = 128,
	MACHINE_MARKS = 2,
	/* Roster deadline. Existing ticket holders may finish account proof. */
	START_WAIT_MILLISECONDS = 45000,
	/* a reservation whose lobby isn't up this long after it was taken is
	refused */
	HOST_WAIT_MILLISECONDS = 30000,
	/* a result the site never takes is let go after this long */
	DONE_WAIT_MILLISECONDS = 300000,
	/* a drop that could not be done yet (the machine still joining) tried
	again this much later */
	DROP_RETRY_MILLISECONDS = 1000,
	MAXIMUM_MACHINES = HALO_PORT_MAXIMUM_NETWORK_MACHINES,
	MAXIMUM_SLOTS = SERVER_LINK_MATCH_PLAYERS,
	/* a match started short: the most bots for each of its people */
	MATCH_BOTS_PER_PLAYER = 3,
	PLAYLISTS_SIZE = 256,
	RESULT_SIZE = 8192,
};

enum
{
	_state_idle = 0,
	_state_reserved,
	_state_waiting,
	_state_playing,
	_state_done,
};

static char const *const state_names[] = { "idle", "reserved", "waiting", "playing", "done" };

#define MATCHMAKING_NOTICE "This game is for matchmaking."

/* (network_server_manager.c's server states, as dedicated.c has them) */
enum
{
	SERVER_STATE_PREGAME = 0,
	SERVER_STATE_INGAME = 1,
	SERVER_STATE_POSTGAME = 2,
};

/* ---------- globals */

static struct
{
	boolean initialized;
	boolean active;
	/* the server adds bots to a match started short (the site's "bots") */
	boolean bots;
	char playlists[PLAYLISTS_SIZE];
	int state;
	unsigned long state_time;
	/* the match taken (state past idle) */
	struct server_link_match match;
	char invite[128];
	/* the last match refused, and why; the last one finished, even after
	acknowledgment or timeout, so a late offer cannot replay it */
	char refused_id[SERVER_LINK_MATCH_ID_SIZE];
	char refused_reason[96];
	char done_id[SERVER_LINK_MATCH_ID_SIZE];
	char result[RESULT_SIZE];
	boolean changed;
	boolean started;
	unsigned long start_time;
	/* the playlist's veto (the site's "veto"): running, done (the pick
	stands, or none was offered), and the next picks used */
	boolean veto_running;
	boolean veto_done;
	int picks_used;
	/* the match started (or ended unplayed) only after waiting the whole
	START_WAIT: those who never came are no-shows */
	boolean waited;
	/* how long each reserved place stayed open while the game was full (not
	crowded): one held out long enough is never a no-show
	(control_link_match_note_room) */
	struct control_link_match_room room;
	/* each machine index of the game */
	struct
	{
		boolean present;
		unsigned long seen_time;
		boolean admitted;
		boolean profile_bound;
		unsigned int serial;
		int slot;
		int team;
		int players;
		unsigned char account[16];
		boolean told;
		unsigned long drop_time;
		boolean refused;
		/* a profile's good ticket, waiting for the machine to be verified
		as its account (slot, team, players and account kept above) */
		boolean pending;
		unsigned long pending_time;
	} machines[MAXIMUM_MACHINES];
	/* the marks (machine_marks) of machines refused in this match */
	unsigned long long refused[MAXIMUM_REFUSED];
	long refused_count;
	/* each player datum's slot (1 + the slot; 0 none), kept as its machine
	was admitted: datum is the datum index it was kept for */
	struct
	{
		long datum;
		int slot;
		unsigned long admission;
	} player_slots[HALO_PORT_MAXIMUM_NETWORK_PLAYERS];
	/* each reserved slot: whether its machine came, and whether it left the
	game while it was played */
	struct
	{
		boolean arrived;
		boolean quit;
		unsigned long admission, last_played;
		boolean scored;
		long score;
		short kills, deaths, team;
	} slots[MAXIMUM_SLOTS];
} matchmaking;
static void initialize(
	void)
{
	char const *playlists = getenv("HALO_DEDICATED_MATCHMAKING");

	matchmaking.initialized = TRUE;
	if (!playlists || !playlists[0] || !getenv("HALO_DEDICATED") || !getenv("HALO_DEDICATED")[0])
		return;
	if (strlen(playlists) >= sizeof(matchmaking.playlists) ||
		strspn(playlists, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-, ") != strlen(playlists) ||
		!playlists[strspn(playlists, ", ")])
	{
		platform_log("matchmaking: invalid playlist configuration, countdown held");
		matchmaking.active = TRUE;
		return;
	}
	snprintf(matchmaking.playlists, sizeof(matchmaking.playlists), "%s", playlists);
	matchmaking.active = TRUE;
	matchmaking.state = _state_idle;
	matchmaking.changed = TRUE;
	platform_log("matchmaking: this server plays the site's matches (%s); it is on no list", playlists);
}
static void set_state(
	int state)
{
	if (matchmaking.state != state)
		error(_error_silent, "matchmaking: %s -> %s", state_names[matchmaking.state], state_names[state]);
	matchmaking.state = state;
	matchmaking.state_time = system_milliseconds();
	matchmaking.changed = TRUE;
}

/* whether a playlist is one the server plays (its list, comma separated) */
static boolean plays(
	char const *playlist)
{
	char const *at = matchmaking.playlists;
	size_t length = strlen(playlist);

	while (*at)
	{
		size_t word = strcspn(at, ", ");

		if (word == length && !strncmp(at, playlist, length))
			return TRUE;
		at += word;
		at += strspn(at, ", ");
	}
	return FALSE;
}

static void hex(
	unsigned char const *bytes,
	long count,
	char *text)
{
	static char const digits[] = "0123456789abcdef";
	long index;

	for (index = 0; index < count; index++)
	{
		text[2 * index] = digits[bytes[index] >> 4];
		text[2 * index + 1] = digits[bytes[index] & 15];
	}
	text[2 * count] = 0;
}

static void forget_machines(
	void)
{
	csmemset(matchmaking.machines, 0, sizeof(matchmaking.machines));
	csmemset(matchmaking.slots, 0, sizeof(matchmaking.slots));
	csmemset(matchmaking.refused, 0, sizeof(matchmaking.refused));
	matchmaking.refused_count = 0;
	csmemset(matchmaking.player_slots, 0, sizeof(matchmaking.player_slots));
	matchmaking.waited = FALSE;
	csmemset(&matchmaking.room, 0, sizeof(matchmaking.room));
}

static unsigned long long mark_of(
	char kind,
	void const *bytes,
	long size)
{
	unsigned char const *at = (unsigned char const *)bytes;
	unsigned long long hash = 1469598103934665603ULL ^ (unsigned char)kind;
	long index;

	for (index = 0; index < size; index++)
		hash = (hash ^ at[index]) * 1099511628211ULL;
	return hash ? hash : 1;
}

/* what a machine is known by (0 for each it hasn't): a hash of the
moderator key its game proved (a Delta client's, the same each time it
joins, and not another's to claim) and of its address (which a tunneled
join may change). Never its hardware ID: a client says that of itself, so
anyone could claim another's, and cloned systems share one */
static void machine_marks(
	long machine_index,
	unsigned long long *marks)
{
	unsigned char key[32];
	unsigned long address = network_game_server_machine_address(machine_index);

	marks[0] = server_moderation_machine_key(machine_index, key) ? mark_of('k', key, sizeof(key)) : 0;
	marks[1] = address ? mark_of('a', &address, sizeof(address)) : 0;
}

/* whether a machine was refused before in this match */
static boolean refused_before(
	long machine_index)
{
	unsigned long long marks[MACHINE_MARKS];
	long index, mark;

	machine_marks(machine_index, marks);
	for (index = 0; index < matchmaking.refused_count; index++)
	{
		for (mark = 0; mark < MACHINE_MARKS; mark++)
		{
			if (marks[mark] && matchmaking.refused[index] == marks[mark])
				return TRUE;
		}
	}
	return FALSE;
}

/* every machine in the game dropped (the match over or cancelled), and a
fresh invite, so the last one lets no one in */
static void clear_game(
	void)
{
	struct network_game_server *server = global_network_game_server_get();
	struct network_game *game = server ? network_game_server_get_game(server) : NULL;
	long index;
	/* Multiple local seats share the same transport. */
	boolean dropped[MAXIMUM_MACHINES] = { FALSE };

	if (game)
	{
		for (index = 0; index < HALO_PORT_MAXIMUM_NETWORK_PLAYERS; index++)
		{
			struct network_player *player = &game->players[index];

			long machine = player->machine_index;
			if (network_player_is_valid(player) && machine >= 0 && machine < MAXIMUM_MACHINES && !dropped[machine])
			{
				dropped[machine] = TRUE;
				(void)network_game_server_drop_machine(machine, _rejection_code_game_is_closed);
			}
		}
	}
	forget_machines();
	p2p_new_match_invite();
	matchmaking.invite[0] = 0;
	matchmaking.started = FALSE;
	matchmaking.veto_running = FALSE;
	matchmaking.veto_done = FALSE;
	matchmaking.picks_used = 0;
	server_link_use_match(NULL, 0, 0);
	dedicated_server_hold_countdown(TRUE);
}

static void go_idle(
	void)
{
	clear_game();
	csmemset(&matchmaking.match, 0, sizeof(matchmaking.match));
#ifdef HALO_HALO2
	/* (the idle game plays the game type's own weapons) */
	h2_match_loadout_set("");
#endif
	set_state(_state_idle);
}

static void refuse(
	struct server_link_match const *match,
	char const *reason)
{
	snprintf(matchmaking.refused_id, sizeof(matchmaking.refused_id), "%s", match->id);
	snprintf(matchmaking.refused_reason, sizeof(matchmaking.refused_reason), "%s", reason);
	matchmaking.changed = TRUE;
	error(_error_silent, "matchmaking: refused a match (%s on %s): %s", match->game_type, match->map, reason);
}

/* a reservation the site gave */
/* the site's reservation again for the match taken, with players who
searched later (control_link_match_grows) */
static void grow_match(
	struct server_link_match const *match)
{
	struct network_game_server *server = global_network_game_server_get();
	struct network_game *game = server ? network_game_server_get_game(server) : NULL;
	int index, kept = 0, players = 0;
	boolean same_setup;

	if (!game || match->player_count <= matchmaking.match.player_count || match->bots || match->vetoes)
		return;
	same_setup = !strcmp(match->playlist, matchmaking.match.playlist) && !strcmp(match->map, matchmaking.match.map) &&
		!strcmp(match->game_type, matchmaking.match.game_type) && !strcmp(match->loadout, matchmaking.match.loadout) &&
		match->teams == matchmaking.match.teams;
	for (index = 0; index < matchmaking.match.player_count && index < match->player_count; index++)
	{
		if (!memcmp(&match->players[index], &matchmaking.match.players[index], sizeof(match->players[index])))
			kept++;
	}
	for (index = 0; index < match->player_count; index++)
		players += match->players[index].players;
	if (!control_link_match_grows(matchmaking.state == _state_waiting || matchmaking.state == _state_playing,
		same_setup, kept, matchmaking.match.player_count, match->player_count, players,
		game ? (int)game->maximum_players : 0))
	{
		error(_error_silent, "matchmaking: the site's match again with %d machines, not taken", match->player_count);
		return;
	}
	if (!server_link_use_match(match->id, 1, game->maximum_players))
		return;
	error(_error_silent, "matchmaking: the match grew from %d to %d machines (later searchers)",
		matchmaking.match.player_count, match->player_count);
	matchmaking.match.player_count = match->player_count;
	matchmaking.match.expires = match->expires;
	memcpy(matchmaking.match.players, match->players, sizeof(matchmaking.match.players));
	matchmaking.match.bots = match->bots;
	matchmaking.changed = TRUE;
}

static void take_match(
	struct server_link_match const *match)
{
	char reason[160];
	unsigned long now = (unsigned long)time(NULL);

	/* (the match taken, again: more players, who searched later, fill its
	open places, and the bots make room: server_matchmaking_bots counts
	the reserved places. Else nothing new: the site sends it with each
	answer until the status shows it) */
	if (!strcmp(match->id, matchmaking.match.id))
	{
		grow_match(match);
		return;
	}
	if (!strcmp(match->id, matchmaking.refused_id) ||
		!strcmp(match->id, matchmaking.done_id))
	{
		return;
	}
	if (matchmaking.state != _state_idle)
	{
		refuse(match, "busy");
		return;
	}
	if (match->expires && match->expires <= now)
	{
		refuse(match, "expired");
		return;
	}
	if (!plays(match->playlist))
	{
		refuse(match, "not one of this server's playlists");
		return;
	}
	if (match->vetoes || match->bots || match->loadout[0])
	{
		refuse(match, "unsupported playlist options");
		return;
	}
	if (!dedicated_server_can_play(match->map, match->game_type, reason, sizeof(reason)))
	{
		refuse(match, reason);
		return;
	}
	{
		struct dedicated_status status;
		dedicated_server_get_status(&status);
		if (match->minimum_players > status.maximum_players)
		{
			refuse(match, "playlist minimum exceeds server capacity");
			return;
		}
		if (!server_link_use_match(match->id, 0, status.maximum_players))
		{
			refuse(match, "reservation no longer available or over capacity");
			return;
		}
	}
	matchmaking.match = *match;
	forget_machines();
	dedicated_server_hold_countdown(TRUE);
	dedicated_server_play(match->map, match->game_type);
	p2p_new_match_invite();
	matchmaking.invite[0] = 0;
	matchmaking.started = FALSE;
	matchmaking.veto_running = FALSE;
	matchmaking.veto_done = match->vetoes < 1 || match->pick_count < 1;
	matchmaking.picks_used = 0;
	set_state(_state_reserved);
	error(_error_silent, "matchmaking: took a match: %s on %s%s%s, %ld machines, at least %d players, %d bots",
		match->game_type, match->map, match->loadout[0] ? ", loadout " : "", match->loadout, (long)match->player_count,
		match->minimum_players, matchmaking.bots ? match->bots : 0);
}

/* a machine dropped, told why once (FALSE: not yet, it is still joining);
remember: no ticket or no proof (it showed no ticket, or a profile's
ticket it was never verified for, or verified as another account), so it
gets no second full wait in this match, on one list (any other reason, a
ticket that failed its check, a slot taken, leaves it nothing to answer
for) */
static boolean drop_machine(
	long machine_index,
	char const *why,
	boolean remember)
{
	unsigned long now = system_milliseconds();

	if (matchmaking.machines[machine_index].drop_time &&
		now - matchmaking.machines[machine_index].drop_time < DROP_RETRY_MILLISECONDS)
	{
		return FALSE;
	}
	matchmaking.machines[machine_index].drop_time = now;
	if (remember && !matchmaking.machines[machine_index].refused)
	{
		unsigned long long marks[MACHINE_MARKS];
		long mark;

		matchmaking.machines[machine_index].refused = TRUE;
		machine_marks(machine_index, marks);
		for (mark = 0; mark < MACHINE_MARKS; mark++)
		{
			if (marks[mark] && matchmaking.refused_count < MAXIMUM_REFUSED)
				matchmaking.refused[matchmaking.refused_count++] = marks[mark];
		}
	}
	if (!matchmaking.machines[machine_index].told)
	{
		matchmaking.machines[machine_index].told = TRUE;
		/* Removal may need retries. A rejected proof no longer holds
		 * a reservation while the transport drains. */
		matchmaking.machines[machine_index].pending = FALSE;
		(void)chat_host_notice((int)machine_index, MATCHMAKING_NOTICE);
		error(_error_silent, "matchmaking: dropping machine #%ld: %s", machine_index, why);
	}
	return network_game_server_drop_machine(machine_index, _rejection_code_game_is_closed);
}

static boolean drop(
	long machine_index,
	char const *why)
{
	return drop_machine(machine_index, why, FALSE);
}

/* how many of the game's players each machine has, into counts */
static void machine_players(
	struct network_game *game,
	short *counts)
{
	long index;

	csmemset(counts, 0, sizeof(short) * MAXIMUM_MACHINES);
	if (!game)
		return;
	for (index = 0; index < HALO_PORT_MAXIMUM_NETWORK_PLAYERS; index++)
	{
		struct network_player *player = &game->players[index];

		if (network_player_is_valid(player) && player->machine_index >= 0 && player->machine_index < MAXIMUM_MACHINES)
			counts[player->machine_index]++;
	}
}

/* the machine is one of the server's own bots (mpbots_lobby.c's: a
virtual machine that needs no ticket) */
static boolean machine_is_bot(
	long machine)
{
#if HALO_MPBOTS
	return mpbots_machine_is_bot(machine) ? TRUE : FALSE;
#else
	(void)machine;
	return FALSE;
#endif
}

/* a machine let in to its ticket's slot (FALSE: the slot is another
machine's) */
static boolean admit_machine(
	long machine,
	unsigned char const *account,
	int slot,
	int team,
	int players)
{
	long other;

	/* (a slot is one machine's at a time: the same account may come back
	into it once its machine has left) */
	for (other = 0; other < MAXIMUM_MACHINES; other++)
	{
		if (other != machine && matchmaking.machines[other].admitted && matchmaking.machines[other].slot == slot)
			return FALSE;
	}
	matchmaking.machines[machine].admitted = TRUE;
	matchmaking.machines[machine].pending = FALSE;
	matchmaking.machines[machine].slot = slot;
	matchmaking.machines[machine].team = team;
	matchmaking.machines[machine].players = players;
	csmemcpy(matchmaking.machines[machine].account, account, 16);
	matchmaking.slots[slot].admission++;
	matchmaking.slots[slot].arrived = TRUE;
	matchmaking.slots[slot].quit = FALSE;
	matchmaking.changed = TRUE;
	error(_error_silent, "matchmaking: machine #%ld took slot %d (%s, %d player%s)", machine, slot,
		team < 0 ? "no team" : team == 0 ? "red" : "blue", players, players == 1 ? "" : "s");
	return TRUE;
}

/* Attendance is historical for no-show reporting. Only live claims
 * consume reservations: a returning player needs the normal ticket
 * window even when their connection fills the last place. */
static long reserved_places_open(
	void)
{
	boolean claimed[CONTROL_LINK_MATCH_ROOM_SLOTS];
	long index, machine, open = 0;

	csmemset(claimed, 0, sizeof(claimed));
	for (machine = 0; machine < MAXIMUM_MACHINES; machine++)
	{
		int slot = matchmaking.machines[machine].slot;

		if (slot >= 0 && slot < CONTROL_LINK_MATCH_ROOM_SLOTS &&
			(matchmaking.machines[machine].admitted || matchmaking.machines[machine].pending))
			claimed[slot] = TRUE;
	}
	for (index = 0; index < matchmaking.match.player_count; index++)
	{
		int slot = matchmaking.match.players[index].slot;

		if (slot >= 0 && slot < CONTROL_LINK_MATCH_ROOM_SLOTS && !claimed[slot])
			open += matchmaking.match.players[index].players;
	}
	return open;
}

/* whether machines without a ticket push out reserved players: the game
has no place left, and they have more players than the reserved places
no machine claimed yet (so not all of them can be the match's players).
A machine that joins takes its place in the game before its ticket comes:
its own place is never counted against it */
static boolean crowded_by_unticketed(
	struct network_game *game,
	short const *counts)
{
	long machine, unticketed = 0;

	if (matchmaking.state != _state_waiting || !game)
		return FALSE;
	for (machine = 0; machine < MAXIMUM_MACHINES; machine++)
	{
		if (counts[machine] && !matchmaking.machines[machine].admitted && !matchmaking.machines[machine].pending &&
			!machine_is_bot(machine))
		{
			unticketed += counts[machine];
		}
	}
	return control_link_match_crowded((int)game->maximum_players, (int)game->player_count, (int)unticketed,
		(int)reserved_places_open()) != 0;
}

/* whether the game is full while reserved places are still open (a match
player coming now finds no room) */
static boolean full_with_places_open(
	struct network_game *game)
{
	return matchmaking.state == _state_waiting && game &&
		control_link_match_full((int)game->maximum_players, (int)game->player_count, (int)reserved_places_open());
}

/* (each frame of the wait, before anyone is dropped) the reserved places
open while the game is full and not crowded, for the no-shows */
static void note_room(
	boolean full,
	boolean crowded,
	unsigned long now)
{
	int open[CONTROL_LINK_MATCH_ROOM_SLOTS];
	long index, machine;
	boolean was_full = matchmaking.room.last != 0;

	if (matchmaking.state != _state_waiting)
		return;
	csmemset(open, 0, sizeof(open));
	for (index = 0; index < matchmaking.match.player_count; index++)
	{
		int slot = matchmaking.match.players[index].slot;

		if (slot < 0 || slot >= CONTROL_LINK_MATCH_ROOM_SLOTS || matchmaking.slots[slot].arrived)
			continue;
		for (machine = 0; machine < MAXIMUM_MACHINES; machine++)
		{
			if (matchmaking.machines[machine].pending && matchmaking.machines[machine].slot == slot)
				break;
		}
		open[slot] = machine == MAXIMUM_MACHINES;
	}
	control_link_match_note_room(&matchmaking.room, full, crowded, (unsigned int)now, open,
		CONTROL_LINK_MATCH_ROOM_SLOTS);
	if (!was_full && matchmaking.room.last)
		error(_error_silent, "matchmaking: the game is full and reserved places are still open");
}

/* A connection index can be reused before the next roster sample. */
void server_matchmaking_machine_gone(long machine)
{
	if (machine < 0 || machine >= MAXIMUM_MACHINES || !matchmaking.machines[machine].present)
		return;
	if (matchmaking.machines[machine].admitted)
	{
		if (matchmaking.state == _state_playing)
			matchmaking.slots[matchmaking.machines[machine].slot].quit = TRUE;
		matchmaking.changed = TRUE;
	}
	csmemset(&matchmaking.machines[machine], 0, sizeof(matchmaking.machines[machine]));
}

/* each machine of the game let in by its ticket, or dropped */
static void admit(
	struct network_game *game)
{
	short counts[MAXIMUM_MACHINES];
	unsigned long now = system_milliseconds();
	long machine;
	boolean open = matchmaking.state == _state_waiting || matchmaking.state == _state_playing;
	boolean crowded, full;

	machine_players(game, counts);
	/* Retire all departures before counting seats or processing returns.
	 * A reconnect can take a lower machine index in the same update. */
	for (machine = 0; machine < MAXIMUM_MACHINES; machine++)
	{
		unsigned char verified[16];
		if (!counts[machine])
			server_matchmaking_machine_gone(machine);
		else if (matchmaking.machines[machine].admitted && matchmaking.machines[machine].profile_bound &&
			delta_peer_game_machine_verified_account((int)machine, verified) &&
			csmemcmp(verified, matchmaking.machines[machine].account, sizeof(verified)))
		{
			int slot = matchmaking.machines[machine].slot;
			long index;
			/* Positive account replacement, not a transient proof gap.
			 * Do not report mutable scores from a shared player datum.
			 * Keep the datum itself marked until a fresh player spawns. */
			for (index = 0; index < HALO_PORT_MAXIMUM_NETWORK_PLAYERS; index++)
				if (matchmaking.player_slots[index].slot == slot + 1 &&
					matchmaking.player_slots[index].admission == matchmaking.slots[slot].admission)
					matchmaking.player_slots[index].slot = 0;
			if (matchmaking.slots[slot].last_played == matchmaking.slots[slot].admission)
				matchmaking.slots[slot].scored = FALSE;
			if (matchmaking.state == _state_playing)
				matchmaking.slots[slot].quit = TRUE;
			matchmaking.machines[machine].admitted = FALSE;
			matchmaking.changed = TRUE;
			drop_machine(machine, "verified account changed after admission", TRUE);
			counts[machine] = 0; /* A synchronous drop may already have cleared this machine. */
		}
		else if (matchmaking.machines[machine].admitted &&
			counts[machine] > matchmaking.machines[machine].players)
		{
			/* Retire the reservation before processing any returning machine.
			 * Keep existing player bindings for quit scores, but never bind
			 * extra players while a transport removal is outstanding. */
			if (matchmaking.state == _state_playing)
				matchmaking.slots[matchmaking.machines[machine].slot].quit = TRUE;
			matchmaking.machines[machine].admitted = FALSE;
			matchmaking.changed = TRUE;
			drop(machine, "more players than its ticket");
			counts[machine] = 0;
		}
	}
	/* (machines without a ticket that push out reserved players get no
	wait; while the game is full with reserved places open, a short one) */
	crowded = crowded_by_unticketed(game, counts);
	full = full_with_places_open(game);
	note_room(full, crowded, now);
	for (machine = 0; machine < MAXIMUM_MACHINES; machine++)
	{
		unsigned char ticket[SERVER_LINK_TICKET_SIZE];
		unsigned char verified[16];
		unsigned int serial = 0;
		boolean has_ticket, verified_now;
		unsigned long wait;

		if (!counts[machine])
			continue;
		/* (the server's own bots: no ticket, no slot) */
		if (machine_is_bot(machine))
			continue;
		if (!matchmaking.machines[machine].present)
		{
			matchmaking.machines[machine].present = TRUE;
			matchmaking.machines[machine].seen_time = now;
		}
		/* A kick can be requested before the transport is ready. Never
		 * let that machine claim a seat while its removal is pending. */
		if (matchmaking.machines[machine].told)
		{
			drop(machine, "removal pending");
			continue;
		}
		if (matchmaking.machines[machine].admitted)
			continue;
		if (!open)
		{
			drop(machine, "no match is being played here");
			continue;
		}
		has_ticket = delta_peer_game_machine_match_ticket((int)machine, ticket, &serial);
		/* Proof can arrive after expiry or after the match was withdrawn.
		 * Recheck the retained ticket on that frame, not every waiting tick. */
		verified_now = has_ticket && (matchmaking.machines[machine].pending ||
			serial != matchmaking.machines[machine].serial) &&
			delta_peer_game_machine_verified_account((int)machine, verified);
		if (has_ticket && (serial != matchmaking.machines[machine].serial || verified_now))
		{
			unsigned char account[16];
			int slot = 0, team = -1, players = 0, profile = 0;
			char const *why = "";

			matchmaking.machines[machine].serial = serial;
			if (server_link_check_ticket(ticket, (unsigned int)time(NULL), account, &slot, &team, &players, &profile,
				&why))
			{
				drop(machine, why);
				continue;
			}
			if (counts[machine] > players)
			{
				drop(machine, "more players than its ticket");
				continue;
			}
			matchmaking.machines[machine].profile_bound = profile != 0;
			if (profile)
			{
				/* (a profile's slot: only that account, verified, takes it) */
				/* Resending a valid ticket cannot extend the identity deadline. */
				if (!matchmaking.machines[machine].pending)
					matchmaking.machines[machine].pending_time = now;
				matchmaking.machines[machine].pending = TRUE;
				matchmaking.machines[machine].slot = slot;
				matchmaking.machines[machine].team = team;
				matchmaking.machines[machine].players = players;
				csmemcpy(matchmaking.machines[machine].account, account, sizeof(account));
			}
			else
			{
				if (!admit_machine(machine, account, slot, team, players))
					drop(machine, "its slot is taken");
				continue;
			}
		}
		if (matchmaking.machines[machine].pending)
		{
			long other;
			if (counts[machine] > matchmaking.machines[machine].players)
			{
				drop(machine, "more players than its ticket");
				continue;
			}
			int action;

			/* (its slot taken by another machine meanwhile: nothing to wait
			for) */
			for (other = 0; other < MAXIMUM_MACHINES; other++)
			{
				if (other != machine && matchmaking.machines[other].admitted &&
					matchmaking.machines[other].slot == matchmaking.machines[machine].slot)
				{
					break;
				}
			}
			/* (verified holds the account from here: admit_machine copies it
			into the machine's) */
			action = control_link_match_pending(other < MAXIMUM_MACHINES, verified_now, verified_now &&
				!csmemcmp(verified, matchmaking.machines[machine].account, sizeof(verified)),
				(unsigned int)(now - matchmaking.machines[machine].pending_time), refused_before(machine));
			if (action == CONTROL_LINK_MATCH_PENDING_SLOT_TAKEN)
				drop(machine, "its slot is taken");
			else if (action == CONTROL_LINK_MATCH_PENDING_OTHER_ACCOUNT)
				drop_machine(machine, "verified as another account than its ticket's", TRUE);
			else if (action == CONTROL_LINK_MATCH_PENDING_NOT_VERIFIED)
			{
				/* (remembered: a holder of someone else's ticket gets no second
				long wait to hold its owner out) */
				drop_machine(machine, "not verified as its ticket's account", TRUE);
			}
			else if (action == CONTROL_LINK_MATCH_PENDING_ADMIT && !admit_machine(machine, verified,
				matchmaking.machines[machine].slot, matchmaking.machines[machine].team,
				matchmaking.machines[machine].players))
			{
				drop(machine, "its slot is taken");
			}
			continue;
		}
		/* (no ticket yet: a ticket is always looked at first, above) */
		wait = (unsigned long)control_link_match_ticket_wait(matchmaking.state == _state_playing, full,
			refused_before(machine));
		if (crowded)
			drop(machine, "no ticket, and the game's places are the match's");
		else if (now - matchmaking.machines[machine].seen_time >= wait)
			drop_machine(machine, "no ticket", TRUE);
	}
}

/* each player of the game kept with the slot their machine was admitted to,
once (a datum index is a player's own: a datum used again is another's) */
static void keep_player_slots(
	void)
{
	boolean sampled[MAXIMUM_SLOTS] = { FALSE };
	struct data_iterator iterator;
	struct player_datum *player;

	if (!player_data)
		return;
	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		long machine = player->network_player_data.machine_index;
		long index = DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index);

		if (index < 0 || index >= HALO_PORT_MAXIMUM_NETWORK_PLAYERS ||
			player->quit_out_of_game ||
			machine < 0 || machine >= MAXIMUM_MACHINES)
		{
			continue;
		}
		/* A rejected or departed transport can leave unbound players
		 * behind. Remember their salted IDs without crediting a slot.
		 * Pending tickets may still bind their existing players. */
		if (matchmaking.machines[machine].told || !matchmaking.machines[machine].present)
		{
			if (matchmaking.player_slots[index].datum == iterator.datum_index)
				continue;
			matchmaking.player_slots[index].datum = iterator.datum_index;
			matchmaking.player_slots[index].slot = 0;
			continue;
		}
		if (!matchmaking.machines[machine].admitted)
			continue;
		/* Retain the previous score until the returning machine actually
		 * fields a player. All split-screen players share one admission. */
		int slot = matchmaking.machines[machine].slot;
		if (matchmaking.player_slots[index].datum != iterator.datum_index)
		{
			matchmaking.player_slots[index].datum = iterator.datum_index;
			matchmaking.player_slots[index].slot = slot + 1;
			matchmaking.player_slots[index].admission = matchmaking.slots[slot].admission;
			matchmaking.slots[slot].last_played = matchmaking.slots[slot].admission;
		}
		/* Mirror the first live screen used by keep_result. Retain only the
		 * last admitted sample if the simulation recycles its player datum. */
		if (sampled[slot] || matchmaking.player_slots[index].slot != slot + 1 ||
			matchmaking.player_slots[index].admission != matchmaking.slots[slot].admission)
			continue;
		sampled[slot] = TRUE;
		matchmaking.slots[slot].scored = TRUE;
		matchmaking.slots[slot].team = player->team_index;
		matchmaking.slots[slot].kills = player->statistics.kills[0];
		matchmaking.slots[slot].deaths = player->statistics.deaths;
		matchmaking.slots[slot].score = game_engine && game_engine->get_player_score ?
			game_engine->get_player_score(iterator.datum_index, _get_score_individual) : 0;
	}
}

/* Tickets cap seats. Only connected, admitted players count toward a start.
 * A pending machine must finish admission or leave before the lobby rolls. */
static boolean countdown_ready(struct network_game *game, unsigned long now, long *slots, long *players)
{
	short counts[MAXIMUM_MACHINES];
	long machine;
	boolean pending = FALSE;

	*slots = *players = 0;
	if (!game)
		return FALSE;
	machine_players(game, counts);
	for (machine = 0; machine < MAXIMUM_MACHINES; machine++)
	{
		if (!counts[machine] || machine_is_bot(machine))
			continue;
		if (!matchmaking.machines[machine].admitted || matchmaking.machines[machine].told ||
			counts[machine] > matchmaking.machines[machine].players)
		{
			pending = TRUE;
			continue;
		}
		(*slots)++;
		*players += counts[machine];
	}
	return !pending && *players >= matchmaking.match.minimum_players && *players >= game->minimum_players &&
		(*slots == matchmaking.match.player_count || now - matchmaking.state_time >= START_WAIT_MILLISECONDS);
}

/* Only defer a no-show result if outstanding proofs can reach both
 * minima. Never count these machines toward starting the game. */
static boolean pending_can_fill(struct network_game *game, unsigned long now, long players)
{
	short counts[MAXIMUM_MACHINES];
	short seats[CONTROL_LINK_MATCH_ROOM_SLOTS] = {0};
	long machine;

	if (!game || now - matchmaking.state_time >= START_WAIT_MILLISECONDS + IDENTITY_WAIT_MILLISECONDS)
		return FALSE;
	machine_players(game, counts);
	/* A later machine can win a pending slot in this same update. */
	for (machine = 0; machine < MAXIMUM_MACHINES; machine++)
	{
		long slot = matchmaking.machines[machine].slot;
		if (matchmaking.machines[machine].admitted && slot >= 0 && slot < CONTROL_LINK_MATCH_ROOM_SLOTS)
			seats[slot] = -1;
	}
	for (machine = 0; machine < MAXIMUM_MACHINES; machine++)
	{
		long slot = matchmaking.machines[machine].slot;
		unsigned long since = matchmaking.machines[machine].pending_time;
		if (!counts[machine] || !matchmaking.machines[machine].pending || matchmaking.machines[machine].told ||
			slot < 0 || slot >= CONTROL_LINK_MATCH_ROOM_SLOTS || counts[machine] > matchmaking.machines[machine].players ||
			since - matchmaking.state_time >= START_WAIT_MILLISECONDS ||
			now - since >= (unsigned long)control_link_match_identity_wait(refused_before(machine)))
			continue;
		/* Two connections presenting the same reservation share one claim. */
		if (seats[slot] >= 0 && counts[machine] > seats[slot])
		{
			players += counts[machine] - seats[slot];
			seats[slot] = counts[machine];
		}
	}
	return players >= matchmaking.match.minimum_players && players >= game->minimum_players;
}

static void put(
	char *text,
	long size,
	long *length,
	char const *format,
	...)
{
	va_list arguments;
	int written;

	if (*length >= size - 1)
		return;
	va_start(arguments, format);
	written = vsnprintf(text + *length, (size_t)(size - *length), format, arguments);
	va_end(arguments);
	if (written > 0)
		*length += written;
	if (*length > size - 1)
		*length = size - 1;
}

/* the reserved player of a slot: its index in the match's players, NONE for
none */
static long reserved_of_slot(
	int slot)
{
	long index;

	for (index = 0; index < matchmaking.match.player_count; index++)
	{
		if (matchmaking.match.players[index].slot == slot)
			return index;
	}
	return NONE;
}

/* the match's result kept for the site: completed (the game was played to
its end), else why not */
static void keep_result(
	boolean completed,
	char const *reason)
{
	long length = 0;
	long index;
	boolean first = TRUE;
	boolean listed[MAXIMUM_SLOTS];
	boolean teams = matchmaking.match.teams ? TRUE : FALSE;

	csmemset(listed, 0, sizeof(listed));
	put(matchmaking.result, RESULT_SIZE, &length, "{\"id\": \"%s\", \"completed\": %s", matchmaking.match.id,
		completed ? "true" : "false");
	if (reason)
		put(matchmaking.result, RESULT_SIZE, &length, ", \"reason\": \"%s\"", reason);
	put(matchmaking.result, RESULT_SIZE, &length, ", \"seconds\": %lu",
		matchmaking.started ? (system_milliseconds() - matchmaking.start_time) / 1000 : 0UL);
	/* (a veto's next pick played: which, and the vetoes) */
	if (matchmaking.picks_used)
	{
		put(matchmaking.result, RESULT_SIZE, &length, ", \"map\": \"%s\", \"game_type\": \"%s\", \"vetoed\": %d",
			matchmaking.match.map, matchmaking.match.game_type, matchmaking.picks_used);
	}
	if (completed && teams && game_engine)
	{
		put(matchmaking.result, RESULT_SIZE, &length, ", \"team_scores\": [%ld, %ld]", game_engine_get_team_score(0),
			game_engine_get_team_score(1));
	}
	else
		put(matchmaking.result, RESULT_SIZE, &length, ", \"team_scores\": null");
	put(matchmaking.result, RESULT_SIZE, &length, ", \"players\": [");
	/* (the game's players, by the slot their machine was admitted to: kept
	with each player as it was, so two who quit, or one who quit and came
	back, are never another's; a player still in the game first) */
	if (completed && player_data)
	{
		long pass;

		keep_player_slots();
		for (pass = 0; pass < 2; pass++)
		{
			struct data_iterator iterator;
			struct player_datum *player;

			data_iterator_new(&iterator, player_data);
			while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
			{
				long index = DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index);
				long reserved;
				int slot;
				boolean quit;
				char account[33];
				long score = 0;

				if (index < 0 || index >= HALO_PORT_MAXIMUM_NETWORK_PLAYERS ||
					matchmaking.player_slots[index].datum != iterator.datum_index || !matchmaking.player_slots[index].slot)
				{
					continue;
				}
				slot = matchmaking.player_slots[index].slot - 1;
				if (matchmaking.player_slots[index].admission != matchmaking.slots[slot].last_played)
					continue;
				quit = player->quit_out_of_game || matchmaking.slots[slot].quit ||
					matchmaking.player_slots[index].admission != matchmaking.slots[slot].admission;
				reserved = reserved_of_slot(slot);
				if (reserved == NONE || listed[slot] || (pass == 0) == quit)
					continue;
				listed[slot] = TRUE;
				hex(matchmaking.match.players[reserved].account, 16, account);
				if (game_engine && game_engine->get_player_score)
					score = game_engine->get_player_score(iterator.datum_index, _get_score_individual);
				put(matchmaking.result, RESULT_SIZE, &length, "%s{\"account\": \"%s\", \"slot\": %d, \"team\": ",
					first ? "" : ", ", account, slot);
				if (teams)
					put(matchmaking.result, RESULT_SIZE, &length, "%d", (int)player->team_index);
				else
					put(matchmaking.result, RESULT_SIZE, &length, "null");
				put(matchmaking.result, RESULT_SIZE, &length, ", \"score\": %ld, \"kills\": %d, \"deaths\": %d, "
					"\"quit\": %s}", score, (int)player->statistics.kills[0], (int)player->statistics.deaths,
					quit ? "true" : "false");
				first = FALSE;
			}
		}
	}
	/* (the reserved players the game has no player of: never came, or quit
	before anything was counted) */
	for (index = 0; index < matchmaking.match.player_count; index++)
	{
		int slot = matchmaking.match.players[index].slot;
		char account[33];

		if (listed[slot])
			continue;
		hex(matchmaking.match.players[index].account, 16, account);
		put(matchmaking.result, RESULT_SIZE, &length, "%s{\"account\": \"%s\", \"slot\": %d, \"team\": ",
			first ? "" : ", ", account, slot);
		if (completed && matchmaking.slots[slot].scored &&
			(matchmaking.slots[slot].quit || matchmaking.slots[slot].admission != matchmaking.slots[slot].last_played))
		{
			if (teams)
				put(matchmaking.result, RESULT_SIZE, &length, "%d", (int)matchmaking.slots[slot].team);
			else
				put(matchmaking.result, RESULT_SIZE, &length, "null");
			put(matchmaking.result, RESULT_SIZE, &length,
				", \"score\": %ld, \"kills\": %d, \"deaths\": %d, \"quit\": true}",
				matchmaking.slots[slot].score, (int)matchmaking.slots[slot].kills, (int)matchmaking.slots[slot].deaths);
			first = FALSE;
			continue;
		}
		if (matchmaking.match.players[index].team >= 0)
			put(matchmaking.result, RESULT_SIZE, &length, "%d", matchmaking.match.players[index].team);
		else
			put(matchmaking.result, RESULT_SIZE, &length, "null");
		/* (a no-show only when the server waited the whole START_WAIT for
		them) */
		put(matchmaking.result, RESULT_SIZE, &length, ", \"arrived\": %s, \"quit\": %s%s}",
			matchmaking.slots[slot].arrived ? "true" : "false", matchmaking.slots[slot].quit ? "true" : "false",
			control_link_match_no_show(matchmaking.slots[slot].arrived, matchmaking.waited,
				control_link_match_kept_out(&matchmaking.room, slot)) ?
			", \"no_show\": true" : "");
		first = FALSE;
	}
	put(matchmaking.result, RESULT_SIZE, &length, "]}");
	snprintf(matchmaking.done_id, sizeof(matchmaking.done_id), "%s", matchmaking.match.id);
	error(_error_silent, "matchmaking: the match %s (%s)", completed ? "was played" : "ended unplayed",
		reason ? reason : "its game ended");
	set_state(_state_done);
}

/* ---------- public code */

static void update_match_countdown(struct network_game *game, unsigned long now)
{
	long slots, players;

	if (countdown_ready(game, now, &slots, &players))
	{
		if (matchmaking.started)
			return;
		error(_error_silent, "matchmaking: starting with %ld of %ld machines (%ld players)", slots,
			(long)matchmaking.match.player_count, players);
		matchmaking.waited = slots < matchmaking.match.player_count;
		matchmaking.started = TRUE;
		matchmaking.start_time = now;
		dedicated_server_hold_countdown(FALSE);
		dedicated_server_start_soon();
	}
	else
	{
		if (matchmaking.started)
		{
			dedicated_server_hold_countdown(TRUE);
			matchmaking.started = FALSE;
		}
		if (now - matchmaking.state_time >= START_WAIT_MILLISECONDS &&
			(!game || players < matchmaking.match.minimum_players || players < game->minimum_players) &&
			!pending_can_fill(game, now, players))
		{
			matchmaking.waited = TRUE;
			keep_result(FALSE, "no_players");
			clear_game();
		}
	}
}

boolean server_matchmaking_active(
	void)
{
	if (!matchmaking.initialized)
		initialize();
	return matchmaking.active;
}
/* ChupathingyCE server interface. This host accepts its configured playlists
   and does not advertise donated hosting or bot fill. */

char const *server_matchmaking_playlists(
	void)
{
	return server_matchmaking_active() ? matchmaking.playlists : "";
}

char const *server_matchmaking_donated_state(
	void)
{
	return "";
}

long server_matchmaking_bots(
	void)
{
	return 0;
}

boolean server_matchmaking_donated(
	void)
{
	return FALSE;
}

void server_matchmaking_mask_address(
	char *text)
{
	(void)text;
}

/* A named variant can be reconfigured while a reservation is waiting. */
static boolean reserved_lobby_matches(struct network_game *game)
{
	long index, seats = 0;
	if (!game || !!game->variant.universal_variant.teams != !!matchmaking.match.teams ||
		game->maximum_players < matchmaking.match.minimum_players ||
		game->maximum_players < game->minimum_players)
		return FALSE;
	/* The selected variant can cap seats below the server setting. Count
	 * split-screen seats, including those still waiting to connect. */
	for (index = 0; index < matchmaking.match.player_count; ++index)
		seats += matchmaking.match.players[index].players;
	return seats <= game->maximum_players &&
		dedicated_server_match_ready(matchmaking.match.map, matchmaking.match.game_type);
}

void server_matchmaking_update(
	void)
{
	static struct server_link_match heard;
	struct network_game_server *server;
	struct network_game *game;
	char cancel[SERVER_LINK_MATCH_ID_SIZE];
	char done[SERVER_LINK_MATCH_ID_SIZE];
	unsigned long now = system_milliseconds();
	word state = SERVER_STATE_PREGAME;
	int news;

	if (!server_matchmaking_active())
		return;
	server = global_network_game_server_get();
	game = server ? network_game_server_get_game(server) : NULL;
	if (server)
		state = network_game_server_get_state(server, NULL);
	/* the site's word */
	news = server_link_take_match(&heard, cancel, done);
	if ((news & SERVER_LINK_MATCH_DONE) && matchmaking.result[0] && !strcmp(done, matchmaking.done_id))
	{
		matchmaking.result[0] = 0;
		matchmaking.changed = TRUE;
		if (matchmaking.state == _state_done)
			go_idle();
	}
	if (news & SERVER_LINK_MATCH_CANCEL && matchmaking.state != _state_idle && !strcmp(cancel, matchmaking.match.id))
	{
		/* The network server enters play before this update binds its first
		 * roster. Apply the in-game cancellation policy on that frame too. */
		if (matchmaking.state == _state_playing || matchmaking.state == _state_done ||
			(matchmaking.state == _state_waiting && state == SERVER_STATE_INGAME))
			error(_error_silent, "matchmaking: the site cancelled the match, but its game is under way: played on");
		else
		{
			error(_error_silent, "matchmaking: the site cancelled the match");
			go_idle();
		}
	}
	/* Unlink wipes the feed. A later control poll can also replace
	 * a cancellation notification before this frame sees it. The
	 * accepted roster, not a remembered notification, owns the lobby. */
	if ((matchmaking.state == _state_reserved || matchmaking.state == _state_waiting) &&
		state == SERVER_STATE_PREGAME && !server_link_has_match())
		go_idle();
	if (news & SERVER_LINK_MATCH_NEW)
		take_match(&heard);
	/* Only an accepted roster extension can update the local deadline.
	 * Never dismantle a game that has already entered play or loading. */
	if ((matchmaking.state == _state_reserved || matchmaking.state == _state_waiting) &&
		state == SERVER_STATE_PREGAME && matchmaking.match.expires &&
		(!server || matchmaking.state == _state_reserved || !network_game_server_game_is_loading(server)) &&
		matchmaking.match.expires <= (unsigned long)time(NULL))
	{
		refuse(&matchmaking.match, "expired");
		go_idle();
	}
	now = system_milliseconds();
	switch (matchmaking.state)
	{
	case _state_reserved:
		/* (its lobby up on the match's map, with the new invite: the site
		gives the invite to the match's players) */
		if (server && state == SERVER_STATE_PREGAME && network_game_server_lobby_is_open(server) &&
			reserved_lobby_matches(game) &&
			p2p_hosting_invite(matchmaking.invite, (int)sizeof(matchmaking.invite)))
		{
			set_state(_state_waiting);
			break;
		}
		if (now - matchmaking.state_time >= HOST_WAIT_MILLISECONDS)
		{
			refuse(&matchmaking.match, "its game could not be hosted");
			go_idle();
		}
		break;
	case _state_waiting:
	{
		if (!server || (state == SERVER_STATE_PREGAME && !network_game_server_game_is_loading(server) &&
			!reserved_lobby_matches(game)))
		{
			refuse(&matchmaking.match, "lobby changed");
			go_idle();
			break;
		}
		admit(game);
		if (state == SERVER_STATE_PREGAME && server_matchmaking_pregame(game))
			network_game_server_send_game_data_pregame(server);
		if (state == SERVER_STATE_INGAME)
		{
			/* Bind the first live roster before a disconnect can retire its machine. */
			keep_player_slots();
			set_state(_state_playing);
			break;
		}
		if (network_game_server_game_is_loading(server))
			break;
		update_match_countdown(game, now);
		break;
	}
	case _state_playing:
		admit(game);
		keep_player_slots();
		if (state == SERVER_STATE_POSTGAME)
			keep_result(TRUE, NULL);
		else if (state == SERVER_STATE_PREGAME && (!server || !network_game_server_game_is_loading(server)))
		{
			/* (back in the lobby without a carnage report: the game ended
			early, as when everyone left) */
			keep_result(TRUE, "ended");
		}
		break;
	case _state_done:
		/* (back in the lobby: everyone out, a new invite; the result stays
		until the site takes it) */
		if (state == SERVER_STATE_PREGAME && (matchmaking.invite[0] || matchmaking.started))
			clear_game();
		if (now - matchmaking.state_time >= DONE_WAIT_MILLISECONDS)
		{
			error(_error_silent, "matchmaking: the site never took the result; letting it go");
			matchmaking.result[0] = 0;
			go_idle();
		}
		break;
	default:
		admit(game);
		break;
	}
}

boolean server_matchmaking_pregame(
	struct network_game *game)
{
	boolean changed = FALSE;
	long index;

	if (!server_matchmaking_active() || !game || !game->variant.universal_variant.teams)
		return FALSE;
	for (index = 0; index < HALO_PORT_MAXIMUM_NETWORK_PLAYERS; index++)
	{
		struct network_player *player = &game->players[index];
		long machine;

		if (!network_player_is_valid(player))
			continue;
		machine = player->machine_index;
		if (machine < 0 || machine >= MAXIMUM_MACHINES || !matchmaking.machines[machine].admitted ||
			matchmaking.machines[machine].team < 0 || player->team_index == matchmaking.machines[machine].team)
		{
			continue;
		}
		player->team_index = (char)matchmaking.machines[machine].team;
		changed = TRUE;
	}
	return changed;
}

long server_matchmaking_status_json(
	char *text,
	long size)
{
	long length = 0;
	char const *at;
	boolean first = TRUE;
	long machine;

	if (!server_matchmaking_active())
		return 0;
	put(text, size, &length, "\"match\": {\"state\": \"%s\", \"playlists\": [", state_names[matchmaking.state]);
	for (at = matchmaking.playlists; *at;)
	{
		size_t word = strcspn(at, ", ");

		if (word && word < 64)
		{
			put(text, size, &length, "%s\"%.*s\"", first ? "" : ", ", (int)word, at);
			first = FALSE;
		}
		at += word;
		at += strspn(at, ", ");
	}
	put(text, size, &length, "]");
	if (matchmaking.state != _state_idle)
	{
		put(text, size, &length, ", \"id\": \"%s\"", matchmaking.match.id);
		/* (the places taken, so the site sees a grown match was: #4128) */
		put(text, size, &length, ", \"places\": %d", matchmaking.match.player_count);
	}
	if ((matchmaking.state == _state_waiting || matchmaking.state == _state_playing) && matchmaking.invite[0])
		put(text, size, &length, ", \"invite\": \"%s\"", matchmaking.invite);
	if (matchmaking.state == _state_waiting || matchmaking.state == _state_playing)
	{
		put(text, size, &length, ", \"arrived\": [");
		first = TRUE;
		for (machine = 0; machine < MAXIMUM_MACHINES; machine++)
		{
			char account[33];

			if (!matchmaking.machines[machine].admitted)
				continue;
			hex(matchmaking.machines[machine].account, 16, account);
			put(text, size, &length, "%s\"%s\"", first ? "" : ", ", account);
			first = FALSE;
		}
		put(text, size, &length, "]");
	}
	if (matchmaking.refused_id[0])
	{
		put(text, size, &length, ", \"refused\": {\"id\": \"%s\", \"reason\": \"", matchmaking.refused_id);
		for (at = matchmaking.refused_reason; *at; at++)
		{
			if (*at >= 0x20 && *at < 0x7F && *at != '"' && *at != '\\')
				put(text, size, &length, "%c", *at);
		}
		put(text, size, &length, "\"}");
	}
	if (matchmaking.result[0])
		put(text, size, &length, ", \"result\": %s", matchmaking.result);
	put(text, size, &length, "}");
	return length < size - 1 ? length : 0;
}

boolean server_matchmaking_status_changed(
	void)
{
	boolean changed = matchmaking.changed;

	matchmaking.changed = FALSE;
	return changed;
}

#elif defined(HALO_GAME_BROWSER)
#include "cseries.h"
#include "server_matchmaking.h"

/* (the game's own dedicated mode, outside the server program: no site, so
no matchmaking) */

boolean server_matchmaking_active(
	void)
{
	return FALSE;
}

char const *server_matchmaking_playlists(
	void)
{
	return "";
}

char const *server_matchmaking_donated_state(
	void)
{
	return "";
}

void server_matchmaking_update(
	void)
{
}

long server_matchmaking_bots(
	void)
{
	return 0;
}

boolean server_matchmaking_pregame(
	struct network_game *game)
{
	(void)game;
	return FALSE;
}

long server_matchmaking_status_json(
	char *text,
	long size)
{
	(void)text;
	(void)size;
	return 0;
}

boolean server_matchmaking_status_changed(
	void)
{
	return FALSE;
}

boolean server_matchmaking_donated(
	void)
{
	return FALSE;
}

void server_matchmaking_mask_address(
	char *text)
{
	(void)text;
}

#endif
