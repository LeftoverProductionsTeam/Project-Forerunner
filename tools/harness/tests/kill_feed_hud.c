/* Adapted from OpenCE 0d2a97cb8f (chestahh) for native pickups, tinted
 * names and the optional local medal queue. */
#include "harness.h"
#include <limits.h>
#include <wchar.h>

typedef unsigned short word;
typedef unsigned long pixel32;
#define NUMBEROF(a) (sizeof(a) / sizeof((a)[0]))
#define csmemcpy memcpy
#include "messages.inc"

struct hud_messaging_datum_definition
{
	struct hud_message_definition messages[NUMBER_OF_HUD_MESSAGES_PER_DATUM];
	boolean leave_first_line_blank;
};
static struct
{
	struct hud_messaging_datum_definition message_data[NUMBER_OF_HUD_MESSAGING_DATUMS];
	byte magic_number;
} globals, *hud_messaging_globals = &globals;
static pixel32 hud_message_tints[NUMBER_OF_HUD_MESSAGING_DATUMS][NUMBER_OF_HUD_MESSAGES_PER_DATUM][HUD_MESSAGE_TEXT_CAPACITY];
static long tick;
static long game_time_get(void) { return tick; }

#define HALO_MEDAL_ICONS 1
static boolean holding;
static int personal_lines;
static void medal_hud_hold(boolean hold) { holding = hold; }
static void medal_hud_printed(short local, long time, short number)
{
	if (!holding)
		personal_lines++;
}

#include "under_test.inc"

int main(int argc, char **argv)
{
	struct hud_message_definition *lines = globals.message_data[0].messages;
	struct hud_message_definition *pickup = NULL;
	pixel32 personal[HUD_MESSAGE_TEXT_CAPACITY] = { 0xff00ff00 };
	pixel32 other[HUD_MESSAGE_TEXT_CAPACITY] = { 0xff0000ff };
	int players = atoi(argv[1]);
	int i;

	hud_print_message_tinted(0, L"Your kill", personal);
	tick++;
	hud_add_item_message(0, 10, 2, 1);
	for (i = 1; i < NUMBER_OF_HUD_MESSAGES_PER_DATUM; i++)
		if (lines[i].valid && lines[i].item_definition_index == 10)
			pickup = &lines[i];
	CHECK(pickup, "pickup was not queued");
	for (tick = 2; tick < players; tick++)
		hud_print_kill_feed_message(0, L"Other kill", other);
	CHECK(globals.magic_number == NUMBER_OF_HUD_MESSAGES_PER_DATUM, "replaced a full HUD");
	CHECK(pickup->item_definition_index == 10 && pickup->quantity == 2 && pickup->message_offset == 1, "lost pickup");
	CHECK(!wcscmp(lines[0].text, L"Your kill") && lines[0].tint_index &&
		hud_message_tints[0][lines[0].tint_index - 1][0] == personal[0], "lost personal message or tint");
	for (i = 1; i < NUMBER_OF_HUD_MESSAGES_PER_DATUM; i++)
		if (&lines[i] != pickup)
			CHECK(lines[i].valid && !wcscmp(lines[i].text, L"Other kill") && lines[i].tint_index &&
				hud_message_tints[0][lines[i].tint_index - 1][0] == other[0], "lost bystander tint");

	hud_print_kill_feed_message(1, L"Second viewer", NULL);
	CHECK(globals.message_data[1].messages[0].valid, "one full HUD blocked another");
	CHECK(!holding && personal_lines == 1, "bystander message consumed or blocked a personal medal");
	pickup->valid = FALSE;
	hud_print_kill_feed_message(0, L"Next kill", NULL);
	CHECK(!wcscmp(pickup->text, L"Next kill") && !pickup->tint_index && pickup->item_definition_index == NONE,
		"feed did not reuse the expired slot cleanly");
	hud_print_message(0, L"Your death");
	CHECK(!wcscmp(lines[0].text, L"Your death") && !lines[0].tint_index, "ordinary replacement failed");
	CHECK(!holding && personal_lines == 2, "personal medal delivery did not resume");
	return 0;
}
