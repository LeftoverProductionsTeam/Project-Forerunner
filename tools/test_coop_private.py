"""PC co-op listing regression, adapted from Milenko's ChupathingyCE 354315aae8."""

from harness import function, read
from test_hud_button_style import run_c


MENU = read("port/linux/game/menu_functions.c")


def test_host_listing_controls():
    config = read("port/linux/src/port_config.c")
    assert '"network.coop_public", _config_boolean, "false"' in config
    assert '"network.host_public", _config_boolean, "true"' in config
    create = function(MENU, "multiplayer_host")
    assert create.index("host_listing_select(campaign_chooser, TRUE)") < create.index("ui_widget_port_host(")
    assert "!local_only && multiplayer.mode == _multiplayer_mode_host_internet && !multiplayer.game_private" in create
    assert "host_listing_select(hosting_cooperative(), new_game)" in function(MENU, "host_initialize")
    assert "host_starts_private(hosting_cooperative())" in function(MENU, "host_setup_defaults")
    assert "host_private_set(!multiplayer.game_private)" in function(MENU, "host_setup_change")
    update = function(MENU, "server_settings_update")
    assert "!pending && cooperative != multiplayer.listing_cooperative" in update
    assert update.index("server_settings_listing(list, cooperative)") < update.index("host_private_set(!public)")
    for name in ("host_setup_start", "server_start"):
        start = function(MENU, name)
        assert start.index("host_listing_select(") < start.index("p2p_set_hosting_public(")
        assert "&& !multiplayer.game_private ? multiplayer.game_password : NULL" in " ".join(start.split())


def test_campaign_selection_and_privacy_transitions(tmp_path):
    helpers = ("host_starts_private", "host_listing_select", "host_private_set",
               "server_settings_listing", "host_listing_shown", "pc_menus_host_cooperative_choose")
    run_c(tmp_path, r"""
#include <assert.h>
#include <string.h>
typedef int boolean;
enum { FALSE = 0, TRUE, _multiplayer_mode_host_internet, _multiplayer_mode_host_lan };
struct widget_instance { struct { struct { int selected_index; } list; } parameters; };
static struct { int mode, game_private, listing_cooperative, competitive_private; } multiplayer;
static struct { void *server; } host_setup;
static int host_public = 1, coop_public, online = 1, public_lobby = 1, local;
static int listed, writes, fail_write, warnings, server, cooperative, compatible = 1, accept = 1;
static int config_boolean(const char *key) {
    if (!strcmp(key, "network.host_public")) return host_public;
    if (!strcmp(key, "network.coop_public")) return coop_public;
    if (!strcmp(key, "network.online")) return online;
    assert(!strcmp(key, "network.public_lobby"));
    return public_lobby;
}
static int config_write(const char *key, const char *value) {
    assert(!strcmp(key, "network.coop_public"));
    writes++;
    if (fail_write) return 0;
    coop_public = !strcmp(value, "true");
    return 1;
}
static int ui_widget_port_cooperative_level_choose(const char *name, short difficulty) {
    if (accept) cooperative = 1;
    return accept;
}
#define p2p_set_hosting_public(v) (listed = (v))
#define platform_log(...) (++warnings)
#define named(list,name,index) (list)
#define hosting_cooperative() cooperative
#define network_game_is_splitscreen_local() local
#define global_network_game_server_get() (&server)
#define PIN(v,lo,hi) 1
#define delta_peer_host_coop() compatible
#define campaign_fail() FALSE
#define ui_play_audio_feedback_sound(sound) ((void)0)
#define ui_widget_port_open(...) TRUE
""" + "\n".join(function(MENU, name) for name in helpers) + r"""
int main(void) {
    struct widget_instance spinner = {0};
    host_setup.server = &server;
    multiplayer.mode = _multiplayer_mode_host_internet;
    host_listing_select(FALSE, TRUE);
    server_settings_listing(&spinner, FALSE);
    assert(listed && !multiplayer.game_private);
    /* Rejected campaign picks leave the old public game untouched. */
    compatible = 0;
    assert(!pc_menus_host_cooperative_choose(NULL, "a10", NULL) && listed);
    compatible = 1;
    accept = 0;
    assert(!pc_menus_host_cooperative_choose(NULL, "a10", NULL) && listed);
    accept = 1;
    assert(pc_menus_host_cooperative_choose(NULL, "a10", NULL));
    assert(!listed && multiplayer.game_private && !writes);
    host_private_set(FALSE);
    assert(listed && coop_public && writes == 1);
    assert(pc_menus_host_cooperative_choose(NULL, "a30", NULL));
    host_private_set(FALSE);
    assert(listed && writes == 1);
    /* The other mode's per-game setting survives a round trip. */
    server_settings_listing(&spinner, FALSE);
    host_private_set(TRUE);
    assert(!listed && host_public && writes == 1);
    server_settings_listing(&spinner, TRUE);
    assert(listed && !spinner.parameters.list.selected_index);
    server_settings_listing(&spinner, FALSE);
    assert(!listed && spinner.parameters.list.selected_index && writes == 1);
    /* Reset the old spinner before processing a newly admitted MCC campaign.
       Its stale public row must never opt a private co-op game in. */
    host_listing_select(FALSE, TRUE);
    server_settings_listing(&spinner, FALSE);
    assert(listed && !spinner.parameters.list.selected_index);
    coop_public = 0;
    server_settings_listing(&spinner, TRUE);
    host_private_set(spinner.parameters.list.selected_index != 0);
    assert(!listed && !coop_public && writes == 1);
    /* Campaign-first launch, opposite preferences and a failed save. */
    host_public = 0;
    host_private_set(FALSE);
    host_listing_select(TRUE, TRUE);
    assert(!multiplayer.game_private && writes == 2 && coop_public);
    fail_write = 1;
    warnings = 0;
    host_private_set(TRUE);
    host_listing_select(TRUE, FALSE);
    assert(!listed && multiplayer.game_private && warnings == 1 && writes == 3);
    assert(pc_menus_host_cooperative_choose(NULL, "b30", NULL) && !listed);
    /* LAN and local-only games never acquire an internet listing. */
    multiplayer.mode = _multiplayer_mode_host_lan;
    host_listing_select(TRUE, TRUE);
    server_settings_listing(&spinner, TRUE);
    assert(!listed && !multiplayer.game_private);
    local = 1;
    assert(!host_listing_shown());
    local = 0;
    online = 0;
    assert(!host_listing_shown());
    online = 1;
    public_lobby = 0;
    assert(!host_listing_shown());
    return 0;
}
""")
