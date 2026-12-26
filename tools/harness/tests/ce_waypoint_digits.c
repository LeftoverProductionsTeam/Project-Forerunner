/* CE waypoint glyph layout, adapted from OpenCE b3e7878721
 * (chestahh, AGPL-3.0). The live bitmap may be twice the map's size. */
#include "harness.h"

struct bitmap_group { unsigned short flags; struct { long count; } bitmaps; };
struct bitmap_data { unsigned short flags; long cache_block_index; void *hardware_format, *base_address; };
struct mod_bitmap { long tag_index; struct bitmap_group group; struct bitmap_data *bitmaps; };
struct mod_bitmap_override { struct bitmap_group map_group; struct mod_bitmap *bitmap; };
static struct bitmap_group live_group;
static struct mod_bitmap_override replacement;
static boolean ce_map;
static unsigned long ce_hud_behaviours;
#define bitmap_group_get(index) (&live_group)
#define override_get(index) (&replacement)
#define cache_file_tags_are_ce() ce_map
#define _bitmap_cached_bit 0
#define SET_FLAG(flags, bit, value) ((value) ? ((flags) |= FLAG(bit)) : ((flags) &= ~FLAG(bit)))

#include "digit_scale.inc"

static void check_digits(boolean waypoint, real expected_spacing, real expected_glyph)
{
	real spacing = 1.5f;
	real glyph = hud_number_bitmap_scale(0, waypoint, &spacing);

	CHECK(spacing == expected_spacing && glyph == expected_glyph,
		"flags %x, CE %d, waypoint %d: spacing %g / %g, glyph %g / %g",
		live_group.flags, ce_map, waypoint, spacing, expected_spacing, glyph, expected_glyph);
}

int main(void)
{
	struct mod_bitmap mod = { 0 };

	check_digits(TRUE, 1.5f, 1.5f); /* Xbox */
	ce_map = TRUE;
	check_digits(FALSE, 1.5f, 1.5f); /* ordinary CE number */
	check_digits(TRUE, 0.75f, 0.75f);
	mod.group.flags = FLAG(_bitmap_group_half_hud_scale_bit);
	bitmap_plug(0, &replacement, &mod);
	check_digits(TRUE, 0.75f, 0.375f); /* twice the pixels, same layout */
	check_digits(FALSE, 1.5f, 0.75f);
	mod.tag_index = 0x10000; /* stale handle with the same absolute index */
	check_digits(TRUE, 1.5f, 0.75f);
	mod.tag_index = 0;
	bitmap_unplug(0, &replacement);
	check_digits(TRUE, 0.75f, 0.75f);
	live_group.flags = FLAG(_bitmap_group_half_hud_scale_bit);
	check_digits(TRUE, 1.5f, 0.75f);
	live_group.flags = FLAG(_bitmap_group_force_hud_high_resolution_scale_bit);
	check_digits(TRUE, 1.5f, 0.75f);
	live_group.flags |= FLAG(_bitmap_group_half_hud_scale_bit);
	check_digits(TRUE, 1.5f, 0.375f);
	ce_hud_behaviours = BEHAVIOUR_FLAG(_ce_behaviour_gearbox_meters);
	CHECK(!ce_hud_numbers_halved(), "an unrelated CE behavior suppressed high-resolution scaling");
	ce_hud_behaviours |= BEHAVIOUR_FLAG(_ce_behaviour_hud_number_scale);
	CHECK(ce_hud_numbers_halved(), "legacy digit metrics would be halved twice");
	return 0;
}
