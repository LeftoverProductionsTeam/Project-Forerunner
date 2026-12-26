"""Native HUD guidance survives checkpoints without changing Halo's save allocation."""
from harness import constant, function, macro, read, structure
from test_hud_button_style import run_c


def test_native_nav_storage(tmp_path):
    native = read('source/interface/hud_nav_points.c')
    hud = read('source/interface/hud.h')
    crc = read('source/memory/crc.c')
    players = constant(read('source/networking/network_connection.h'), 'MAXIMUM_NUMBER_OF_LOCAL_PLAYERS')
    legacy = constant(hud, 'MAXIMUM_NUMBER_OF_NAV_POINTS')
    capacity = constant(hud, 'HALO_PORT_MAXIMUM_NAV_POINTS')
    assert (players, legacy, capacity) == (4, 4, 64)
    types = '\n'.join(structure(native, 'hud_nav_point_' + name)
                      for name in ('datum', 'player_datum', 'legacy', 'extension'))
    crc_code = '\n'.join([structure(crc, 'crc_globals'), 'static struct crc_globals crc_globals;',
                         *(function(crc, name) for name in ('crc_new', 'build_crc_table', 'crc_checksum_buffer'))])
    code = '\n'.join(function(native, name) for name in (
        'hud_initialize_nav_points', 'hud_nav_points_checksum', 'hud_nav_points_capture', 'hud_nav_points_restore'))
    run_c(tmp_path, f'''
#define MAXIMUM_NUMBER_OF_LOCAL_PLAYERS {players}
#define MAXIMUM_NUMBER_OF_NAV_POINTS {legacy}
#define HALO_PORT_MAXIMUM_NAV_POINTS {capacity}
''' + macro(native, 'HUD_NAV_EXTENSION_SIGNATURE') + r'''
#include <assert.h>
#include <string.h>
typedef int boolean;
typedef unsigned char byte;
#define TRUE 1
#define FALSE 0
#define NONE (-1)
#define csmemset memset
#define csmemcpy memcpy
#define match_assert(file, line, expr) assert(expr)
#define error(...) ((void)0)
''' + crc_code + '\n' + types + r'''
static struct hud_nav_point_legacy *nav_point_saved;
static struct hud_nav_point_player_datum nav_point_data[MAXIMUM_NUMBER_OF_LOCAL_PLAYERS];
static struct hud_nav_point_player_datum expected[MAXIMUM_NUMBER_OF_LOCAL_PLAYERS];
static struct {
    unsigned long before;
    struct hud_nav_point_legacy slots[MAXIMUM_NUMBER_OF_LOCAL_PLAYERS];
    unsigned long after;
} saved;
static struct {
    unsigned long before;
    struct hud_nav_point_extension data;
    unsigned long after;
} tail;
static int allocations;
static void *game_state_malloc(char const *name, char const *type, long bytes)
{
    assert(++allocations == 1 && bytes == 0xC0 && bytes == sizeof(saved.slots));
    return saved.slots;
}
''' + code + r'''
static void check_legacy(void const *storage, unsigned long bytes)
{
    int p, i;
    /* A populated live session must not leak its extra points into an old save. */
    memset(nav_point_data, 0, sizeof(nav_point_data));
    hud_nav_points_restore(storage, bytes);
    for (p = 0; p < 4; ++p) {
        assert(!memcmp(nav_point_data[p].nav_points, expected[p].nav_points, sizeof(saved.slots[p])));
        for (i = 4; i < 64; ++i)
            assert(nav_point_data[p].nav_points[i].type == NONE);
    }
}

int main(void)
{
    int p, i;
    unsigned long size = sizeof(tail.data);
    struct hud_nav_point_extension original;

    saved.before = tail.before = 0x12345678UL;
    saved.after = tail.after = 0x87654321UL;
    hud_initialize_nav_points();
    for (p = 0; p < 4; ++p)
        for (i = 0; i < 64; ++i) {
            struct hud_nav_point_datum *point = &expected[p].nav_points[i];
            point->nav_index = i % 4;
            point->type = i % 3;
            point->screen_type = p % 3;
            point->z_offset = 0.25f * (i + p);
            point->reference_index = 1000 * p + i;
        }
    memcpy(nav_point_data, expected, sizeof(expected));
    assert(hud_nav_points_capture(&tail.data, size));
    assert(tail.data.signature == 0x3150564eUL);
    for (p = 0; p < 4; ++p)
        assert(!memcmp(saved.slots[p].nav_points, expected[p].nav_points, sizeof(saved.slots[p])));
    original = tail.data;
    memset(nav_point_data, NONE, sizeof(nav_point_data));
    hud_nav_points_restore(&tail.data, size);
    assert(!memcmp(nav_point_data, expected, sizeof(expected)));

    check_legacy(NULL, 0);
    check_legacy(&tail.data, size - 1);
    tail.data.signature ^= 1;
    check_legacy(&tail.data, size);
    tail.data = original;
    tail.data.bytes = ~0UL;
    check_legacy(&tail.data, size);
    tail.data = original;
    tail.data.extra[3][59].reference_index++;
    check_legacy(&tail.data, size);

    /* The last slot alone must not be silently lost on a short save. */
    nav_point_data[3].nav_points[63] = expected[3].nav_points[63];
    memset(&tail.data, 0x5a, size);
    assert(!hud_nav_points_capture(NULL, 0));
    assert(!hud_nav_points_capture(&tail.data, size - 1));
    assert(((byte *)&tail.data)[size - 1] == 0x5a);
    memset(&nav_point_data[3].nav_points[63], NONE, sizeof(struct hud_nav_point_datum));
    assert(hud_nav_points_capture(NULL, 0));
    assert(saved.before == 0x12345678UL && tail.before == saved.before);
    assert(saved.after == 0x87654321UL && tail.after == saved.after);
    assert(allocations == 1);
    return 0;
}
''')
