/*
GUIDE_LAYOUT_TEST.C

The Steam sign-in window's pieces (port/common/ui/host/guide_layout.c):
the QR window (its QR, the link line under it, the two buttons and SIGN
IN WITH PASSWORD below them) and the password form (one field or two)
never overlap and stay in the window, in the Guide's panel and smaller;
and only Steam's own sign-in link is taken as the button's link, shown
without its "https://" (tools/test_guide_layout.py runs it).

SPDX-FileCopyrightText: 2026 The Chupathingy contributors
SPDX-FileCopyrightText: 2026 Milenko x Horrible Dev
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "../src/guide_layout.h"

#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(condition) do { if (!(condition)) { failures++; \
	fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition); } } while (0)

static int overlap(struct guide_rect a, struct guide_rect b)
{
	return a.x < b.x + b.width && b.x < a.x + a.width && a.y < b.y + b.height && b.y < a.y + a.height;
}

static int inside(struct guide_rect inner, struct guide_rect outer)
{
	return inner.x >= outer.x - 0.01f && inner.y >= outer.y - 0.01f &&
		inner.x + inner.width <= outer.x + outer.width + 0.01f &&
		inner.y + inner.height <= outer.y + outer.height + 0.01f;
}

static void check_apart(struct guide_rect const *pieces, int count, struct guide_rect window, const char *what)
{
	int a, b;

	for (a = 0; a < count; a++)
	{
		if (!inside(pieces[a], window))
		{
			failures++;
			fprintf(stderr, "%s: piece %d out of its window\n", what, a);
		}
		for (b = a + 1; b < count; b++)
		{
			if (overlap(pieces[a], pieces[b]))
			{
				failures++;
				fprintf(stderr, "%s: pieces %d and %d overlap\n", what, a, b);
			}
		}
	}
}

static void check_modal(struct guide_rect area)
{
	struct guide_modal_layout layout;

	guide_layout_modal(area, 1, &layout);
	{
		struct guide_rect pieces[] = { layout.title, layout.qr, layout.line, layout.link, layout.status, layout.left,
			layout.right, layout.below };

		check_apart(pieces, (int)(sizeof(pieces) / sizeof(pieces[0])), layout.window, "QR window");
	}
	CHECK(inside(layout.window, area));
	CHECK(layout.qr.width >= 64 && layout.qr.width == layout.qr.height);
	CHECK(layout.link.height > 0 && layout.link.y > layout.line.y && layout.status.y > layout.link.y);
	/* (SIGN IN WITH PASSWORD as wide as the two above it, under them) */
	CHECK(layout.below.y > layout.left.y && layout.below.x == layout.left.x);
	CHECK(layout.below.x + layout.below.width > layout.right.x + layout.right.width - 0.01f);
	CHECK(layout.left.width >= 100 && layout.right.width == layout.left.width);
	/* (a question: no QR, no link, no button below) */
	guide_layout_modal(area, 0, &layout);
	CHECK(layout.qr.width == 0 && layout.link.height == 0 && layout.below.height == 0);
	CHECK(inside(layout.window, area));
}

static void check_form(struct guide_rect area, int fields)
{
	struct guide_form_layout layout;
	struct guide_rect pieces[2 * GUIDE_FORM_MAXIMUM_FIELDS + 7];
	int count = 0, index;

	guide_layout_form(area, fields, &layout);
	CHECK(layout.field_count == fields);
	CHECK(inside(layout.window, area));
	pieces[count++] = layout.title;
	pieces[count++] = layout.help;
	for (index = 0; index < fields; index++)
	{
		pieces[count++] = layout.labels[index];
		pieces[count++] = layout.boxes[index];
		CHECK(layout.boxes[index].width >= 200 && layout.boxes[index].height >= 20);
	}
	pieces[count++] = layout.line;
	pieces[count++] = layout.status;
	pieces[count++] = layout.left;
	pieces[count++] = layout.right;
	pieces[count++] = layout.below;
	CHECK(layout.below.width >= layout.left.width + layout.right.width);
	check_apart(pieces, count, layout.window, fields == 2 ? "password form" : "code form");
}

static void check_links(void)
{
	char shown[64];

	/* (a word longer than a line, a 2, 3 or 4 byte character about the
	line's size, with room for all of it and for little) */
	for (offset = GUIDE_LAYOUT_LINE_SIZE - 6; offset <= GUIDE_LAYOUT_LINE_SIZE + 2; offset++)
	{
		static const char *const characters[] = { "\xC3\xA9", "\xE2\x80\xA6", "\xF0\x9F\x98\x80" };
		int which;

		for (which = 0; which < 3; which++)
		{
			float widths[] = { 100000, 300, 10 };
			int width;

			memset(word, 'a', (size_t)offset);
			word[offset] = 0;
			strcat(word, characters[which]);
			for (index = (int)strlen(word); index < 400; index++)
				word[index] = 'b';
			word[400] = 0;
			for (width = 0; width < 3; width++)
			{
				count = guide_layout_wrap(word, widths[width], 9, measure, NULL, 8, lines, &cut);
				CHECK(count > 0, "a long word wrapped to nothing");
				for (index = 0; index < count; index++)
				{
					CHECK(strlen(lines[index]) < GUIDE_LAYOUT_LINE_SIZE, "line %d too long", index);
					CHECK(utf8_whole(lines[index]), "line %d cut inside a character (at %d, %d)", index, offset,
						which);
				}
			}
		}
	}
	/* (a markdown link right where the output ends: exactly size bytes) */
	{
		int size;

		for (size = 1; size <= 12; size++)
		{
			char *out = malloc((size_t)size);

			guide_layout_plain("ab [cd](https://x) ef [gh](y)", out, size);
			CHECK((int)strlen(out) < size, "plain past its %d bytes", size);
			free(out);
			out = malloc((size_t)size);
			guide_layout_plain("ab \xC3\xA9\xE2\x80\xA6 [\xC3\xA9\xC3\xA9](x)", out, size);
			CHECK(utf8_whole(out), "plain ended inside a character at %d bytes", size);
			free(out);
		}
	}
	{
		char out[4];

		guide_layout_plain("ab\xC3\xA9", out, sizeof(out));
		CHECK(!strcmp(out, "ab"), "a cut character kept: %s", out);
	}
	/* (a picture's tag: up to its own closing tag, not another's) */
	{
		char out[128];

		guide_layout_plain("[img]https://example.com/a[/url]leak[/img]after", out, sizeof(out));
		CHECK(!strcmp(out, "after"), "a picture's tag let words through: %s", out);
		guide_layout_plain("[b]bold[/b] [img]no closing tag", out, sizeof(out));
		CHECK(strstr(out, "bold") != NULL && strstr(out, "[") == NULL, "an unclosed picture: %s", out);
		guide_layout_plain("[IMG]x[/IMG]kept [previewyoutube=a;full][/previewyoutube]too", out, sizeof(out));
		CHECK(!strcmp(out, "kept too"), "capitals or a video: %s", out);
	}
}

/* a focused line too long for its box reads left to right: its start
first, then a character at a time, then its end, then its start again;
always within width, never with "..."; one that fits doesn't move */
static void check_marquee(void)
{
	char out[256], first[256];
	float width = 120;
	unsigned long end_time;
	int moved;

	moved = guide_layout_marquee(long_title, width, 14, measure, NULL, 0, first, sizeof(first));
	CHECK(moved && !strncmp(first, long_title, strlen(first)) && strlen(first) > 0, "the marquee's start: %s", first);
	guide_layout_marquee(long_title, width, 14, measure, NULL, GUIDE_MARQUEE_HOLD - 1, out, sizeof(out));
	CHECK(!strcmp(out, first), "the marquee moved during its hold: %s", out);
	guide_layout_marquee(long_title, width, 14, measure, NULL, GUIDE_MARQUEE_HOLD + GUIDE_MARQUEE_STEP * 3, out,
		sizeof(out));
	CHECK(!strncmp(out, long_title + 3, strlen(out)), "three steps in, not three characters on: %s", out);
	/* (past its end and hold, every so often) */
	end_time = GUIDE_MARQUEE_HOLD + (unsigned long)strlen(long_title) * GUIDE_MARQUEE_STEP;
	for (unsigned long time = 0; time < end_time * 2; time += 37)
	{
		guide_layout_marquee(long_title, width, 14, measure, NULL, time, out, sizeof(out));
		CHECK(measure(NULL, 14, out) <= width, "the marquee past its box at %lu: %s", time, out);
		CHECK(strstr(out, "...") == NULL, "the marquee with dots: %s", out);
		CHECK(strstr(long_title, out) != NULL, "the marquee not a piece of its text: %s", out);
	}
	{
		int found_end = 0;

		for (unsigned long time = 0; time < end_time * 2; time += 37)
		{
			guide_layout_marquee(long_title, width, 14, measure, NULL, time, out, sizeof(out));
			if (strlen(out) && !strcmp(out, long_title + strlen(long_title) - strlen(out)))
				found_end = 1;
		}
		CHECK(found_end, "the marquee never showed its end");
	}
	CHECK(!guide_layout_marquee("Short", 200, 14, measure, NULL, 5000, out, sizeof(out)) && !strcmp(out, "Short"),
		"short text moved: %s", out);
}

/* the description's box scrolls within its lines, and its bar's thumb
stays in the track, its place following the scroll */
static void check_scroll(void)
{
	struct guide_rect track = { 300, 100, 3, 120 }, thumb, before;
	int scroll;

	CHECK(guide_layout_scroll_clamp(-3, 40, 10) == 0, "scrolled above the top");
	CHECK(guide_layout_scroll_clamp(99, 40, 10) == 30, "scrolled past the last line");
	CHECK(guide_layout_scroll_clamp(5, 8, 10) == 0, "a box that shows it all scrolled");
#ifdef HALO_HALO2
	{
		struct guide_scroll_bar bar = { 0 };
		int taken;
		bar.track = track;
		bar.count = 40;
		bar.shown = 10;
		CHECK(guide_layout_scroll_thumb(track, 40, 10, 0, 8, &bar.thumb), "missing workshop thumb");
		guide_layout_scroll_bar_pointer(&bar, 0, 301, 105, 1, 1, 301, 105, &taken);
		CHECK(taken && bar.dragging, "thumb press fell through to a row");
		CHECK(guide_layout_scroll_bar_pointer(&bar, 0, 301, 230, 1, 0, 0, 0, &taken) == 30,
			"thumb did not reach the last page");
		guide_layout_scroll_bar_pointer(&bar, 30, 301, 230, 0, 0, 0, 0, &taken);
		CHECK(!bar.dragging, "drag remained active after release");
	}
#endif
	CHECK(!guide_layout_scroll_thumb(track, 8, 10, 0, 8, &thumb), "a bar for words that all show");
	before = track;
	before.y = -1;
	for (scroll = 0; scroll <= 30; scroll++)
	{
		CHECK(guide_layout_scroll_thumb(track, 40, 10, scroll, 8, &thumb), "no bar for 40 lines in 10");
		CHECK(guide_rect_inside(thumb, track), "the thumb out of its track at %d", scroll);
		CHECK(thumb.height >= 8 && thumb.height < track.height, "the thumb's height %g", thumb.height);
		CHECK(thumb.y > before.y, "the thumb didn't move down at %d", scroll);
		before = thumb;
	}
	CHECK(thumb.y + thumb.height > track.y + track.height - 0.01f, "the thumb not at the bottom at the end");
	guide_layout_scroll_thumb(track, 1000, 10, 0, 8, &thumb);
	CHECK(thumb.height >= 8, "a thumb too small to see: %g", thumb.height);
}

/* (a font with Latin letters only, as the menus' faces: no CJK) */
static int latin_only(void *context, unsigned int codepoint)
{
	(void)context;
	return codepoint < 0x2000;
}

static void check_shown(void)
{
	char out[128];

	/* (a Workshop title: its CJK letters left out, the spaces around them one) */
	CHECK(text_shown("\xE7\xA0\x82\xE6\xBC\xA0 Desert Run \xE7\xA0\x82", latin_only, NULL, out, sizeof(out)) &&
		!strcmp(out, "Desert Run"), "a mixed title: [%s]", out);
	/* (a Workshop title of only CJK letters: its number, never blank) */
	text_shown_or("\xE6\xB2\x99\xE6\xBC\xA0\xE7\x96\xA3\xE7\x8C\xAA", latin_only, NULL,
		"Workshop item 3000000002", out, sizeof(out));
	CHECK(!strcmp(out, "Workshop item 3000000002"), "an all-CJK title: [%s]", out);
	/* (a friend's name of only CJK letters: "Player", never blank) */
	text_shown_name("\xE5\xB0\x8F\xE6\x98\x8E", latin_only, NULL, out, sizeof(out));
	CHECK(!strcmp(out, "Player"), "an all-CJK name: [%s]", out);
	/* (a friend's name with some Latin letters: those) */
	text_shown_name("\xE5\xB0\x8F\xE6\x98\x8E Ming", latin_only, NULL, out, sizeof(out));
	CHECK(!strcmp(out, "Ming"), "a mixed name: [%s]", out);
	/* (a name the font draws whole: as it is, accents too) */
	text_shown_name("Jos\xC3\xA9  Church", latin_only, NULL, out, sizeof(out));
	CHECK(!strcmp(out, "Jos\xC3\xA9 Church"), "a Latin name: [%s]", out);
	/* (a small buffer: never half a character) */
	CHECK(text_shown("Jos\xC3\xA9", latin_only, NULL, out, 5) == 3 && !strcmp(out, "Jos"), "cut: [%s]", out);
}

int main(void)
{
	/* (the Guide's panel in the menus' 640x480, and smaller) */
	struct guide_rect areas[] = { { 16, 38, 608, 398 }, { 16, 38, 608, 340 }, { 0, 0, 360, 300 } };
	size_t index;

	for (index = 0; index < sizeof(areas) / sizeof(areas[0]); index++)
	{
		check_modal(areas[index]);
		check_form(areas[index], 1);
		check_form(areas[index], 2);
	}
	check_links();
	if (failures)
	{
		fprintf(stderr, "%d failed\n", failures);
		return 1;
	}
	printf("guide layout: ok\n");
	return 0;
}
