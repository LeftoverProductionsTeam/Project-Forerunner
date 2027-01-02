/* Adapted for native CE from Milenko and ChupathingyCE contributors, GPL-3.0.
 * https://github.com/ChupathingyCE/chupathingyce/tree/a2010d3263cec19f5c69e2a6875fb2f82185fc86
 * port/common/server/host/server_matchmaking.c and port/linux/host/server_matchmaking.h
 * See THIRD_PARTY_NOTICES.md. No donated hosting, veto or bot-fill advertisement. */
#ifndef SERVER_MATCHMAKING_H
#define SERVER_MATCHMAKING_H
struct network_game;
boolean server_matchmaking_active(void);
char const *server_matchmaking_playlists(void);
char const *server_matchmaking_donated_state(void);
long server_matchmaking_bots(void);
boolean server_matchmaking_donated(void);
void server_matchmaking_mask_address(char *text);
void server_matchmaking_update(void);
void server_matchmaking_machine_gone(long machine_index);
boolean server_matchmaking_pregame(struct network_game *game);
long server_matchmaking_status_json(char *text, long size);
boolean server_matchmaking_status_changed(void);
#endif
