"""Exercise the native vehicle rule resolver shared by direct play and hosted rotations."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import function, read, structure
from test_hud_button_style import run_c


def test_vehicle_rule_precedence(tmp_path):
    source = read("port/linux/game/server_gametypes.c")
    for builder in ("server_gametype_from_text", "server_gametype_build"):
        body = function(source, builder)
        assert body.rindex("server_gametype_apply_rules(") < body.index("server_vehicle_rules_finish(")
    run_c(tmp_path, r"""
#include <assert.h>
#include <string.h>
typedef unsigned char byte;
typedef int boolean;
enum { NONE = -1, FALSE = 0, TRUE = 1, NUMBER_OF_VARIANT_VEHICLES = 6,
       VARIANT_VEHICLE_SET_PC = 254, VARIANT_VEHICLE_SET_CUSTOM = 255 };
struct game_variant { struct { long vehicle_set; } universal_variant; };
struct game_variant_options { byte vehicle_set[2], vehicle_counts[2][6]; };
""" + structure(source, "server_vehicle_rules") + "\n" + function(source, "server_vehicle_rule") +
          "\n" + function(source, "server_vehicle_rules_finish") + r"""
#define apply(key, value) server_vehicle_rule(&rules, key, value, &variant, &options)
#define finish(red, blue) do { \
    server_vehicle_rules_finish(&rules, &variant, &options); \
    assert(options.vehicle_set[0] == (red) && options.vehicle_set[1] == (blue)); \
} while (0)
int main(void) {
    struct game_variant variant = {{1}};
    struct game_variant_options options = {{2, 3}, {{0}}};
    struct server_vehicle_rules empty = {NONE, FALSE, FALSE}, rules = empty;
    finish(2, 3); /* Untouched saved profile. */
    options.vehicle_set[0] = options.vehicle_set[1] = 1; /* SWAT starts with none. */
    apply("vehicle_set", 2);
    finish(2, 2);
    rules = empty;
    apply("team_vehicles", 0);
    apply("vehicle_set", 3);
    apply("ghosts", 2);
    finish(3, 3);
    rules = empty;
    apply("vehicle_set", 3);
    apply("team_vehicles", 0);
    finish(3, 3);
    rules = empty;
    apply("vehicle_set", 1);
    apply("warthogs", 2);
    finish(255, 255);
    assert(variant.universal_variant.vehicle_set == 0);
    assert(options.vehicle_counts[0][0] == 2 && options.vehicle_counts[1][0] == 2);
    rules = empty;
    apply("team_vehicles", 1);
    apply("ghosts", 0);
    apply("vehicle_set", 1);
    finish(254, 254);
    rules = empty;
    apply("team_vehicles", 1); /* file */
    apply("team_vehicles", 2); /* rotation */
    finish(255, 255);
    assert(variant.universal_variant.vehicle_set == 0);
    return 0;
}
""")
