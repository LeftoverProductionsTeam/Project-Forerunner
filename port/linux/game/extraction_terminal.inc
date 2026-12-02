/* Native Extraction gear terminal, rendered with the shared in-game panel style.
 * The host owns selection and transfers in extraction.c.
 * SPDX-License-Identifier: AGPL-3.0-or-later */
#include "extraction.h"

enum
{
	EXTRACTION_PANEL_X = 91, EXTRACTION_PANEL_Y = 44, EXTRACTION_PANEL_WIDTH = 458,
	EXTRACTION_PANEL_HEIGHT = 394, EXTRACTION_PANEL_LEFT = 107, EXTRACTION_PANEL_RIGHT = 533,
	EXTRACTION_PANEL_TABS = 85, EXTRACTION_PANEL_LIST = 148,
	EXTRACTION_PANEL_ROW = 27, EXTRACTION_PANEL_VISIBLE = 8, EXTRACTION_PANEL_STATUS = 375,
	EXTRACTION_PANEL_PROMPTS = 411
};

enum extraction_terminal_tab
{
	_extraction_tab_stash, _extraction_tab_loadout, _extraction_tab_deploy, _extraction_tab_report, _extraction_tab_store,
	NUMBER_OF_EXTRACTION_TABS
};
enum extraction_terminal_page { _extraction_page_list, _extraction_page_actions, _extraction_page_sale, _extraction_page_deploy };

static char const *const extraction_terminal_tabs[] = { "STASH", "LOADOUT", "DEPLOY", "REPORT", "SUPPLY STORE" };
static char const *const extraction_terminal_actions[] = { "Withdraw", "Set primary", "Set secondary", "Sell for 25 credits" };
static struct
{
	boolean requested, open, deploy_with_stash;
	long player, unit, control;
	short tab, page, row, first, selected;
	unsigned int held;
	unsigned long opened_at;
	struct extraction_terminal_view view;
	char const *message;
	float tab_starts[NUMBER_OF_EXTRACTION_TABS], tab_ends[NUMBER_OF_EXTRACTION_TABS];
} extraction_panel;

boolean ui_widget_request_extraction_terminal(long player, long unit, long control)
{
	if (local_player_count() != 1 || !ui_overlay_available() || guide_active() || forge_side.open ||
		ui_widgets_take_input()) return FALSE;
	extraction_panel.player = player;
	extraction_panel.unit = unit;
	extraction_panel.control = control;
	extraction_panel.requested = TRUE;
	return TRUE;
}

static void extraction_panel_close(void)
{
	extraction_panel.open = extraction_panel.requested = FALSE;
	if (!guide_active() && !forge_side.open) platform_guide_capture(0);
}

static boolean extraction_panel_refresh(void)
{
	return extraction_terminal_read(extraction_panel.player, extraction_panel.unit, extraction_panel.control, &extraction_panel.view);
}

static void extraction_panel_tab(short tab)
{
	extraction_panel.tab = tab;
	extraction_panel.page = _extraction_page_list;
	extraction_panel.row = extraction_panel.first = 0;
	extraction_panel.message = NULL;
}

static short extraction_panel_count(void)
{
	if (extraction_panel.page == _extraction_page_sale || extraction_panel.page == _extraction_page_deploy ||
		extraction_panel.tab == _extraction_tab_deploy) return 2;
	if (extraction_panel.page == _extraction_page_actions) return NUMBEROF(extraction_terminal_actions);
	if (extraction_panel.tab == _extraction_tab_stash) return extraction_panel.view.count + 3;
	if (extraction_panel.tab == _extraction_tab_loadout) return extraction_panel.view.count;
	return 0;
}

static void extraction_panel_apply(enum extraction_terminal_action action, short index, short grenade)
{
	extraction_panel.message = extraction_terminal_apply(extraction_panel.player, extraction_panel.unit,
		extraction_panel.control, extraction_panel.view.generation, action, index, grenade);
	extraction_panel.page = _extraction_page_list;
	extraction_panel.row = extraction_panel.first = 0;
	if (!extraction_panel_refresh()) extraction_panel_close();
}

static void extraction_panel_back(void)
{
	if (extraction_panel.page == _extraction_page_deploy)
		extraction_panel_tab(_extraction_tab_deploy);
	else if (extraction_panel.page == _extraction_page_sale)
	{
		extraction_panel.page = _extraction_page_actions;
		extraction_panel.row = 3;
	}
	else if (extraction_panel.page == _extraction_page_actions)
	{
		extraction_panel.page = _extraction_page_list;
		extraction_panel.row = extraction_panel.selected + (extraction_panel.tab == _extraction_tab_stash ? 1 : 0);
	}
	else extraction_panel_close();
	extraction_panel.message = NULL;
}

static boolean extraction_panel_action_allowed(short row)
{
	struct extraction_terminal_item const *item = &extraction_panel.view.items[extraction_panel.selected];
	if (row == 3) return item->recovered;
	return item->available;
}

static void extraction_panel_choose(void)
{
	short row = extraction_panel.row;
	if (!VALID_INDEX(row, extraction_panel_count())) return;
	if (extraction_panel.page == _extraction_page_deploy)
	{
		if (!row) extraction_panel_apply(extraction_panel.deploy_with_stash ?
			_extraction_terminal_deploy : _extraction_terminal_deploy_starter, NONE, NONE);
		else extraction_panel_back();
	}
	else if (extraction_panel.page == _extraction_page_sale)
	{
		if (!row) extraction_panel_apply(_extraction_terminal_sell, extraction_panel.selected, NONE);
		else extraction_panel_back();
	}
	else if (extraction_panel.page == _extraction_page_actions)
	{
		enum extraction_terminal_action const actions[] =
			{ _extraction_terminal_withdraw, _extraction_terminal_primary, _extraction_terminal_secondary };
		if (!extraction_panel_action_allowed(row))
		{
			extraction_panel.message = row == 3 ? "Only recovered weapons can be sold." : "This weapon is unavailable here.";
			return;
		}
		if (row == 3)
		{
			extraction_panel.page = _extraction_page_sale;
			extraction_panel.row = 1; /* Cancel is the safe default. */
			extraction_panel.message = NULL;
		}
		else extraction_panel_apply(actions[row], extraction_panel.selected, NONE);
	}
	else if (extraction_panel.tab == _extraction_tab_deploy)
	{
		extraction_panel.deploy_with_stash = !row;
		extraction_panel.page = _extraction_page_deploy;
		extraction_panel.row = 1;
		extraction_panel.message = NULL;
	}
	else if (extraction_panel.tab == _extraction_tab_stash && !row)
		extraction_panel_apply(_extraction_terminal_deposit, NONE, NONE);
	else if (extraction_panel.tab == _extraction_tab_stash && row > extraction_panel.view.count)
		extraction_panel_apply(_extraction_terminal_withdraw, NONE, row - extraction_panel.view.count - 1);
	else
	{
		extraction_panel.selected = row - (extraction_panel.tab == _extraction_tab_stash ? 1 : 0);
		extraction_panel.page = _extraction_page_actions;
		extraction_panel.row = extraction_panel.first = 0;
		extraction_panel.message = NULL;
	}
}

static void extraction_panel_step(short step)
{
	extraction_panel.row = (short)PIN(extraction_panel.row + step, 0, MAX(extraction_panel_count() - 1, 0));
}

static void extraction_panel_process(void)
{
	unsigned int held = platform_guide_held(), pressed = held & ~extraction_panel.held;
	extraction_panel.held = held;
	/* Use may also map to a tab button under Guide capture. Let it release
	 * without turning the initial open into a second navigation action. */
	if (system_milliseconds() - extraction_panel.opened_at < 200) return;
	if (pressed & GUIDE_INPUT_B)
		extraction_panel_back();
	else if (pressed & GUIDE_INPUT_START)
		extraction_panel_close();
	else if (extraction_panel.page == _extraction_page_list &&
		(pressed & (GUIDE_INPUT_LEFT_BUMPER | GUIDE_INPUT_RIGHT_BUMPER | GUIDE_INPUT_LEFT | GUIDE_INPUT_RIGHT)))
		extraction_panel_tab((extraction_panel.tab + NUMBER_OF_EXTRACTION_TABS +
			((pressed & (GUIDE_INPUT_RIGHT_BUMPER | GUIDE_INPUT_RIGHT)) ? 1 : -1)) % NUMBER_OF_EXTRACTION_TABS);
	else if (pressed & (GUIDE_INPUT_UP | GUIDE_INPUT_DOWN | GUIDE_INPUT_LEFT_TRIGGER | GUIDE_INPUT_RIGHT_TRIGGER))
		extraction_panel_step((pressed & (GUIDE_INPUT_UP | GUIDE_INPUT_LEFT_TRIGGER) ? -1 : 1) *
			(pressed & (GUIDE_INPUT_LEFT_TRIGGER | GUIDE_INPUT_RIGHT_TRIGGER) ? EXTRACTION_PANEL_VISIBLE : 1));
	else if (pressed & GUIDE_INPUT_A)
		extraction_panel_choose();
}

static void extraction_panel_pointer(struct halo_ui_pointer const *pointer)
{
	short tab, clicked;
	float x = pointer->click_x, y = pointer->click_y;
	if (pointer->right_clicks)
		extraction_panel_back();
	else if (pointer->wheel_steps)
		extraction_panel_step((short)-pointer->wheel_steps);
	else if (pointer->left_clicks)
	{
		if (extraction_panel.page == _extraction_page_list &&
			y >= EXTRACTION_PANEL_TABS && y < EXTRACTION_PANEL_TABS + 19)
			for (tab = 0; tab < NUMBER_OF_EXTRACTION_TABS; tab++)
				if (x >= extraction_panel.tab_starts[tab] && x < extraction_panel.tab_ends[tab])
				{
					extraction_panel_tab(tab);
					return;
				}
		if (x < EXTRACTION_PANEL_LEFT || x >= EXTRACTION_PANEL_RIGHT || y < EXTRACTION_PANEL_LIST) return;
		clicked = (short)(y - EXTRACTION_PANEL_LIST) / EXTRACTION_PANEL_ROW;
		if (clicked < EXTRACTION_PANEL_VISIBLE && VALID_INDEX(extraction_panel.first + clicked, extraction_panel_count()))
		{
			extraction_panel.row = extraction_panel.first + clicked;
			extraction_panel_choose();
		}
	}
}

static void extraction_panel_render(void)
{
	struct ui_style_prompt prompts[] = { { UI_BUTTON_A, "ENTER", "SELECT" }, { UI_BUTTON_B, "ESC", "BACK" } };
	struct extraction_terminal_view const *view = &extraction_panel.view;
	char info[128], details[64];
	char const *status = extraction_panel.message;
	short row, count;
	float y = EXTRACTION_PANEL_LIST;
	int theme;
	if (!extraction_panel.open || !ui_overlay_available() || guide_active()) return;
	count = extraction_panel_count();
	ui_overlay_layer(4);
	theme = ui_style_theme_current();
	ui_style_theme(UI_THEME_BLUE);
	ui_style_clock((unsigned int)system_milliseconds());
	ui_style_panel(EXTRACTION_PANEL_X, EXTRACTION_PANEL_Y, EXTRACTION_PANEL_WIDTH, EXTRACTION_PANEL_HEIGHT, 1.f);
	ui_style_text(UI_TEXT_TITLE, EXTRACTION_PANEL_LEFT, EXTRACTION_PANEL_Y + 9, UI_ALIGN_LEFT, "GEAR TERMINAL");
	snprintf(info, sizeof(info), "%lu CREDITS", view->credits);
	ui_style_text(UI_TEXT_HEADING, EXTRACTION_PANEL_RIGHT, EXTRACTION_PANEL_Y + 15, UI_ALIGN_RIGHT, info);
	ui_style_tabs(EXTRACTION_PANEL_LEFT, EXTRACTION_PANEL_RIGHT, EXTRACTION_PANEL_TABS, 19,
		extraction_terminal_tabs, NUMBER_OF_EXTRACTION_TABS, extraction_panel.tab, "Q", "E",
		extraction_panel.tab_starts, extraction_panel.tab_ends);
	if (extraction_panel.page == _extraction_page_deploy)
		snprintf(info, sizeof(info), "%s", extraction_panel.deploy_with_stash ?
			"Deploy with selected gear? Gear taken into the run is at risk." :
			"Deploy with the stash safely banked?");
	else if (extraction_panel.page == _extraction_page_sale)
		snprintf(info, sizeof(info), "Sell %.34s for 25 credits?", view->items[extraction_panel.selected].name);
	else if (extraction_panel.page == _extraction_page_actions)
		snprintf(info, sizeof(info), "%s", view->items[extraction_panel.selected].name);
	else if (extraction_panel.tab == _extraction_tab_loadout || extraction_panel.tab == _extraction_tab_deploy)
		snprintf(info, sizeof(info), "%.27s / %.27s", view->primary[0] ? view->primary : "Carried gear",
			view->secondary[0] ? view->secondary : "Empty");
	else if (extraction_panel.tab == _extraction_tab_stash)
		snprintf(info, sizeof(info), "%d / %d weapons | %d frag | %d plasma", view->count, (int)NUMBEROF(view->items),
			view->grenades[0], view->grenades[1]);
	else if (extraction_panel.tab == _extraction_tab_report)
		snprintf(info, sizeof(info), "%s", view->report_title);
	else
		snprintf(info, sizeof(info), "This map has no supply deliveries.");
	ui_style_text(UI_TEXT_HEADING, EXTRACTION_PANEL_LEFT, 119, UI_ALIGN_LEFT, info);
	if (extraction_panel.tab == _extraction_tab_report)
	{
		for (row = 0; row < view->report_pages; row++)
		{
			ui_style_text(UI_TEXT_LINE, EXTRACTION_PANEL_LEFT + 10, y, UI_ALIGN_LEFT, view->report[row][0]);
			ui_style_text(UI_TEXT_LINE, EXTRACTION_PANEL_LEFT + 10, y + 15, UI_ALIGN_LEFT, view->report[row][1]);
			y += 35;
		}
	}

	extraction_panel.first = (short)PIN(extraction_panel.first,
		MAX(extraction_panel.row - EXTRACTION_PANEL_VISIBLE + 1, 0), extraction_panel.row);
	for (row = extraction_panel.first; row < count && row < extraction_panel.first + EXTRACTION_PANEL_VISIBLE; row++)
	{
		char const *label;
		boolean available = TRUE;
		details[0] = 0;
		if (extraction_panel.page == _extraction_page_deploy)
			label = row ? "Cancel" : "Confirm deployment";
		else if (extraction_panel.page == _extraction_page_sale)
			label = row ? "Cancel" : "Confirm sale";
		else if (extraction_panel.page == _extraction_page_actions)
		{
			label = extraction_terminal_actions[row];
			available = extraction_panel_action_allowed(row);
		}
		else if (extraction_panel.tab == _extraction_tab_deploy)
			label = row ? "Deploy and keep the stash banked" : "Deploy with selected gear";
		else if (extraction_panel.tab == _extraction_tab_stash && !row)
			label = "Deposit carried equipment";
		else if (extraction_panel.tab == _extraction_tab_stash && row > view->count)
		{
			short type = row - view->count - 1;
			label = type ? "Withdraw plasma grenade" : "Withdraw frag grenade";
			snprintf(details, sizeof(details), "%d banked", view->grenades[type]);
			available = view->grenades[type] > 0;
		}
		else
		{
			struct extraction_terminal_item const *item = &view->items[row - (extraction_panel.tab == _extraction_tab_stash ? 1 : 0)];
			label = item->name;
			available = item->available;
			snprintf(details, sizeof(details), "%d loaded / %d spare", item->loaded, item->spare);
		}
		ui_style_row(EXTRACTION_PANEL_LEFT, y, EXTRACTION_PANEL_RIGHT - EXTRACTION_PANEL_LEFT,
			EXTRACTION_PANEL_ROW - 3, row == extraction_panel.row);
		ui_overlay_text(UI_FONT_MENU, 12.f, EXTRACTION_PANEL_LEFT + 10, y + 5, UI_ALIGN_LEFT,
			ui_style_color(available ? UI_COLOR_NAME : UI_COLOR_LABEL), label);
		if (details[0]) ui_style_text(UI_TEXT_LINE, EXTRACTION_PANEL_RIGHT - 10, y + 5, UI_ALIGN_RIGHT, details);
		y += EXTRACTION_PANEL_ROW;
	}
	if (!status && extraction_panel.tab == _extraction_tab_loadout && extraction_panel.page == _extraction_page_list)
		status = count ? "Select a weapon to assign it to a deployment slot." : "Deposit a weapon to prepare your next deployment.";
	if (status) ui_style_text(UI_TEXT_LINE, EXTRACTION_PANEL_LEFT, EXTRACTION_PANEL_STATUS, UI_ALIGN_LEFT, status);
	if (extraction_panel.tab == _extraction_tab_report)
		ui_style_prompts(EXTRACTION_PANEL_RIGHT, EXTRACTION_PANEL_PROMPTS, 13.f, prompts + 1, 1, NULL, NULL);
	else
		ui_style_prompts(EXTRACTION_PANEL_RIGHT, EXTRACTION_PANEL_PROMPTS, 13.f, prompts, NUMBEROF(prompts), NULL, NULL);
	ui_style_theme(theme);
	ui_overlay_layer(0);
}
