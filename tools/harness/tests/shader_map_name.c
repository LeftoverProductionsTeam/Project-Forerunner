#include <assert.h>
#include <ctype.h>
#include <string.h>
#include "under_test.inc"

int main(void)
{
    char name[64];
    prep_map_name(name, sizeof(name), "mcc_maps\\pack.v1\\BIGASS.V3.MAP");
    assert(!strcmp(name, "bigass.v3"));
    prep_map_name(name, sizeof(name), "maps_ce/bigass.v4@ce");
    assert(!strcmp(name, "bigass.v4@ce"));
    prep_map_name(name, sizeof(name), "levels\\test\\bloodgulch\\bloodgulch");
    assert(!strcmp(name, "bloodgulch"));
    prep_map_name(name, sizeof(name), "[H2]_Ivory_Tower@ce");
    assert(!strcmp(name, "[h2]_ivory_tower@ce"));
    prep_map_name(name, sizeof(name), NULL);
    assert(!*name);
    return 0;
}
