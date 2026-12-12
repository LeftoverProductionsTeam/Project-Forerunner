/* Exercise the native wind query between a BSP switch and its next wind tick. */
#include "harness.h"

#define VALID_INDEX(index, count) ((index) >= 0 && (index) < (count))
#define TAG_BLOCK_GET_ELEMENT(block, index, type) \
    ((type *)weather_entry((block), (index)))
enum { _scenario_current_simple_bit, _scenario_current_damped_bit };

struct structure_weather_palette_entry { struct { long index; } wind; };
struct tag_block { long count; struct structure_weather_palette_entry *entries; };
struct structure_bsp { struct tag_block weather_palette; };
struct wind_definition { real local_variation_weight, local_variation_rate, damping; };
struct wind_state { boolean valid; real_vector3d velocity3d; real velocity; };

static struct { short count; struct wind_state wind_states[2]; } wind_globals;
short global_structure_bsp_index, wind_structure_bsp_index;
static struct structure_weather_palette_entry entries[] = { { { 10 } }, { { 11 } } };
static struct structure_bsp bsp = { { 2, entries } };
static struct wind_definition definition = { 0.f, 0.f, 0.5f };
static const real_vector3d zero;
static const real_vector3d *global_zero_vector3d = &zero;

static struct structure_bsp *global_structure_bsp_get(void)
{
    CHECK(global_structure_bsp_index != NONE, "wind query requested an unloaded BSP");
    return &bsp;
}

static void *weather_entry(struct tag_block *block, short index)
{
    CHECK(VALID_INDEX(index, block->count), "wind query indexed outside the current BSP weather palette");
    return &block->entries[index];
}

static struct wind_definition *wind_definition_get(long index)
{
    CHECK(index != NONE, "wind query requested a missing wind tag");
    return &definition;
}

static void wind_variance_get(real_point3d const *position, real_vector3d *wind, real rate, real magnitude)
{
    *wind = zero;
}

#include "weather_wind.inc"

int main(int argc, char **argv)
{
    const char *mode = argv[1];
    real_point3d position = { 0 };
    real_vector3d current = { 99.f, 99.f, 99.f };
    const boolean has_wind = !strcmp(mode, "same-bsp") || !strcmp(mode, "updated-bsp");
    short index = 1;

    wind_globals.count = 2;
    wind_globals.wind_states[1].valid = TRUE;
    wind_globals.wind_states[1].velocity3d = (real_vector3d){ 2.f, 4.f, -6.f };
    wind_globals.wind_states[1].velocity = 1.f;
    if (!strcmp(mode, "shorter-palette"))
        bsp.weather_palette.count = 1;
    else if (!strcmp(mode, "weather-without-wind"))
        entries[1].wind.index = NONE;
    else if (!strcmp(mode, "no-weather"))
        index = NONE;
    else if (!strcmp(mode, "stale-bsp") || !strcmp(mode, "stale-bsp-same-wind"))
    {
        global_structure_bsp_index = 1;
        if (!strcmp(mode, "stale-bsp"))
            entries[1].wind.index = 20;
    }
    else if (!strcmp(mode, "unloaded-bsp"))
        global_structure_bsp_index = wind_structure_bsp_index = NONE;
    else if (!strcmp(mode, "updated-bsp"))
    {
        global_structure_bsp_index = wind_structure_bsp_index = 1;
        entries[1].wind.index = 20;
        wind_globals.wind_states[1].velocity3d = (real_vector3d){ -2.f, 0.f, 8.f };
    }

    scenario_get_current_from_weather_palette(&position, &current, 1 << _scenario_current_damped_bit, index);
    if (has_wind)
    {
        const real_vector3d expected = wind_globals.wind_states[1].velocity3d;
        CHECK(current.i == expected.i * 0.5f && current.j == expected.j * 0.5f && current.k == expected.k * 0.5f,
              "wind from a valid palette should keep its authored damping");
    }
    else
        CHECK(current.i == 0.f && current.j == 0.f && current.k == 0.f,
              "stale or missing current BSP wind should yield still air");
    return 0;
}
