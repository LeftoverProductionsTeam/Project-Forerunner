/*
NETWORK_GATE.H

SPDX-FileCopyrightText: 2026 The Chupathingy contributors
SPDX-License-Identifier: GPL-3.0-or-later

Network gate, HTTP checks, browser and broker handling adapted from Milenko,
ChupathingyCE PR #4109
https://github.com/ChupathingyCE/chupathingyce/commit/d4f4b98d426885ba390bdfe1dcb8e0a3664af797
Browser background work and exact local hosts from PR #3222
https://github.com/ChupathingyCE/chupathingyce/commit/4f34a5fa4403b5b0b975e511c077ffc2397762f6

With internet play off there are no automatic requests outside this
computer. System Link and Direct IP use the game's own sockets. Loopback
HTTP and explicit player requests remain available. The player request
scope belongs to the thread doing the work and must end before that
thread resumes any automatic work. Each HTTP redirect is checked again.
*/

#ifndef NETWORK_GATE_H
#define NETWORK_GATE_H

/* network.online (port_config.c), on every build */
int network_online_allowed(void);

/* A null URL asks whether a request may leave this computer. */
#ifdef HALO_GAME_BROWSER
int network_request_allowed(const char *url);
void network_player_asks_begin(void);
void network_player_asks_end(void);
#else
#include "http_url_rules.h"
/* A standalone server has no player-initiated HTTP actions. */
static inline int network_request_allowed(const char *url)
{
	return http_url_on_this_computer(url) || network_online_allowed();
}
#endif

#define NETWORK_GATE_REFUSED "internet play is off (network.online)"

#endif
