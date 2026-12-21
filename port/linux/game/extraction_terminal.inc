/* Native Extraction gear terminal, rendered with the shared in-game panel style.
 * The host owns selection and transfers in extraction.c.
 * SPDX-License-Identifier: AGPL-3.0-or-later */
#include "extraction.h"
#include "gear.h"
#include "interface/hud_weapon.h"
#include "interface/weapon_hud_interface_definition.h"
#include "items/weapon_definitions.h"
/* The shared texture decoder takes the native hardware-format words. */
unsigned char *xgpu_texture_rgba(const DWORD *resource, unsigned long *width, unsigned long *height);

enum
{
	EXTRACTION_PANEL_X = 91, EXTRACTION_PANEL_Y = 44, EXTRACTION_PANEL_WIDTH = 458,
	EXTRACTION_PANEL_HEIGHT = 394, EXTRACTION_PANEL_LEFT = 107, EXTRACTION_PANEL_RIGHT = 533,
	EXTRACTION_PANEL_TABS = 85, EXTRACTION_PANEL_LIST = 148,
	EXTRACTION_PANEL_ROW = 27, EXTRACTION_PANEL_VISIBLE = 8, EXTRACTION_PANEL_STATUS = 375,
	EXTRACTION_PANEL_PROMPTS = 411,
	EXTRACTION_ICON_COLUMNS = 8, EXTRACTION_ICON_ROWS = 6,
	/* Valid tag datums cannot use absolute indices 0xfffe or 0xfffd. */
	EXTRACTION_ICON_FRAG = -2, EXTRACTION_ICON_PLASMA = -3,
	EXTRACTION_ICON_WIDTH = 84, EXTRACTION_ICON_HEIGHT = 22,
	EXTRACTION_ICON_STRIDE = EXTRACTION_ICON_COLUMNS * EXTRACTION_ICON_WIDTH
};

enum extraction_terminal_tab
{
	_extraction_tab_stash, _extraction_tab_loadout, _extraction_tab_deploy, _extraction_tab_report, _extraction_tab_store,
	_extraction_tab_inventory, _extraction_tab_squad,
	NUMBER_OF_EXTRACTION_TABS, _extraction_tab_evac = NUMBER_OF_EXTRACTION_TABS
};
enum extraction_terminal_page { _extraction_page_list, _extraction_page_actions, _extraction_page_sale, _extraction_page_purchase, _extraction_page_deploy, _extraction_page_carried };

static char const *const extraction_terminal_tabs[] = { "STASH", "LOADOUT", "DEPLOY", "REPORT", "SUPPLIES", "INVENTORY", "MISSIONS" };
static char const *const extraction_field_tabs[] = { "INVENTORY", "OBJECTIVES", "SUPPLIES", "TRANSPORT" };
static short const extraction_field_tab_ids[] = {
	_extraction_tab_inventory, _extraction_tab_squad, _extraction_tab_store, _extraction_tab_evac
};
static char const *const extraction_terminal_actions[] = {
	"Withdraw", "Set primary", "Set secondary", "Sell", "Set first reserve", "Set second reserve",
	"Bank spare ammo", "Refill reserve"
};
static struct
{
	enum extraction_terminal_action action;
	char const *label, *prompt;
} const extraction_deploy_choices[] = {
	{ _extraction_terminal_deploy, "Deploy with selected gear", "Deploy with selected gear? Gear taken into the run is at risk." },
	{ _extraction_terminal_deploy_starter, "Deploy and keep the stash banked", "Deploy with the stash safely banked?" },
	{ _extraction_terminal_deploy_unarmed, "Deploy unarmed", "Deploy unarmed? Your stash stays banked." },
	{ _extraction_terminal_deploy_one, "Deploy with one weapon", "Deploy with one weapon? Your other weapons stay banked." },
	{ _extraction_terminal_deploy_reserve_one, "Deploy with two weapons plus one reserve", "Deploy with three banked weapons?" },
	{ _extraction_terminal_deploy_reserve_two, "Deploy with two weapons plus two reserves", "Deploy with four banked weapons?" }
};
static struct
{
	boolean requested, open, icons_dirty, start_at_store;
	long player, unit, control;
	short tab, page, row, first, selected;
	short deploy_choice;
	short sale_row, sale_count, sale_items[GEAR_CAPACITY], product;
	unsigned int held;
	unsigned long opened_at, icons_requested_at, icons_retry_at;
	struct extraction_terminal_view view;
	char const *message;
	float tab_starts[NUMBER_OF_EXTRACTION_TABS], tab_ends[NUMBER_OF_EXTRACTION_TABS];
} extraction_panel;

static struct
{
	unsigned char pixels[EXTRACTION_ICON_STRIDE * EXTRACTION_ICON_ROWS * EXTRACTION_ICON_HEIGHT * 4];
	long definitions[EXTRACTION_ICON_COLUMNS * EXTRACTION_ICON_ROWS];
	boolean visible[EXTRACTION_ICON_COLUMNS * EXTRACTION_ICON_ROWS];
	int serial, count;
} extraction_icons;

/* The HUD already selects the authored pickup sprite for this weapon. Pack
 * those same sprites into the overlay's single picture texture. */
static void extraction_icon_source(long definition, struct bitmap_data const **bitmap, real_rectangle2d const **clip)
{
	struct weapon_definition const *weapon;
	struct weapon_hud_interface_definition const *interface;
	long index;
	if (definition == EXTRACTION_ICON_FRAG || definition == EXTRACTION_ICON_PLASMA)
	{
		hud_retrieve_grenade_icon(definition == EXTRACTION_ICON_FRAG ? 0 : 1, bitmap, clip);
		return;
	}
	if (definition == NONE || !hud_globals) return;
	weapon = weapon_definition_get(definition);
	index = weapon->weapon.interface_definition.hud_interface.index;
	if (index == NONE) return;
	interface = tag_get('wphi', index);
	if (!interface) return;
	hud_retrieve_bitmap_and_bounding_rect(hud_globals->messaging.messaging_icons.index,
		interface->messaging_icon.sequence_index, 0, bitmap, clip);
}

static int extraction_icon_find(long definition)
{
	int index;
	for (index = 0; index < extraction_icons.count; index++)
		if (extraction_icons.definitions[index] == definition) return index;
	return NONE;
}

static void extraction_icons_build(void)
{
	struct extraction_terminal_view const *view = &extraction_panel.view;
	struct bitmap_data const *last = NULL;
	unsigned char *pixels = NULL;
	unsigned long width = 0, height = 0;
	int slot;
	unsigned long now = system_milliseconds();

	extraction_panel.icons_dirty = FALSE;
	extraction_icons.serial = extraction_icons.serial < 0x5FFFFFFF ? extraction_icons.serial + 1 : 0x50000000;
	if (extraction_icons.serial < 0x50000000) extraction_icons.serial = 0x50000000;
	extraction_icons.count = 0;
	memset(extraction_icons.pixels, 0, sizeof(extraction_icons.pixels));
	for (slot = -2; slot < view->count + view->report_pages + view->carried.count + view->supply_count; slot++)
	{
		int report_row = slot - view->count;
		long definition = slot == -2 ? EXTRACTION_ICON_FRAG :
			slot == -1 ? EXTRACTION_ICON_PLASMA :
			report_row < 0 ? view->items[slot].definition :
			report_row < view->report_pages ? view->report_definitions[report_row] :
			report_row < view->report_pages + view->carried.count ?
			view->carried.items[report_row - view->report_pages].definition :
			view->supply_icons[report_row - view->report_pages - view->carried.count];
		struct bitmap_data const *bitmap = NULL;
		real_rectangle2d const *clip = NULL;
		int index, left, top, right, bottom, drawn_width, drawn_height, x, y, dest_x, dest_y;
		float scale;
		if (definition == NONE || extraction_icon_find(definition) != NONE ||
			extraction_icons.count == NUMBEROF(extraction_icons.definitions)) continue;
		index = extraction_icons.count++;
		extraction_icons.definitions[index] = definition;
		extraction_icons.visible[index] = FALSE;
		extraction_icon_source(definition, &bitmap, &clip);
		if (!bitmap) continue;
		if (last != bitmap)
		{
			void const *hardware = _texture_cache_bitmap_get_hardware_format((struct bitmap_data *)bitmap, FALSE, TRUE);
			if (!hardware && now - extraction_panel.icons_requested_at <= 1250)
			{
				extraction_panel.icons_dirty = TRUE;
				extraction_panel.icons_retry_at = now + 125;
			}
			/* The platform decoder allocates on the C runtime heap. */
			(free)(pixels);
			pixels = hardware ? xgpu_texture_rgba(hardware, &width, &height) : NULL;
			last = bitmap;
		}
		if (!pixels) continue;
		if (clip && (!isfinite(clip->x0) || !isfinite(clip->x1) ||
			!isfinite(clip->y0) || !isfinite(clip->y1))) continue;
		left = clip ? (int)floorf(PIN(clip->x0, 0.f, 1.f) * width + .5f) : 0;
		top = clip ? (int)floorf(PIN(clip->y0, 0.f, 1.f) * height + .5f) : 0;
		right = clip ? (int)floorf(PIN(clip->x1, 0.f, 1.f) * width + .5f) : (int)width;
		bottom = clip ? (int)floorf(PIN(clip->y1, 0.f, 1.f) * height + .5f) : (int)height;
		if (right <= left || bottom <= top) continue;
		scale = MIN((float)(EXTRACTION_ICON_WIDTH - 4) / (right - left),
			(float)(EXTRACTION_ICON_HEIGHT - 2) / (bottom - top));
		drawn_width = MAX(1, (int)((right - left) * scale));
		drawn_height = MAX(1, (int)((bottom - top) * scale));
		dest_x = (index % EXTRACTION_ICON_COLUMNS) * EXTRACTION_ICON_WIDTH + 2;
		dest_y = (index / EXTRACTION_ICON_COLUMNS) * EXTRACTION_ICON_HEIGHT + (EXTRACTION_ICON_HEIGHT - drawn_height) / 2;
		for (y = 0; y < drawn_height; y++)
			for (x = 0; x < drawn_width; x++)
			{
				unsigned char const *sample = pixels +
					((top + y * (bottom - top) / drawn_height) * width + left + x * (right - left) / drawn_width) * 4;
				unsigned char *dest = extraction_icons.pixels + ((dest_y + y) * EXTRACTION_ICON_STRIDE + dest_x + x) * 4;
				memcpy(dest, sample, 4);
				if (dest[3]) extraction_icons.visible[index] = TRUE;
			}
	}
	(free)(pixels);
}

static boolean extraction_icon_draw(long definition, float x, float y, boolean available)
{
	int index = extraction_icon_find(definition);
	float u, v;
	if (index == NONE || !extraction_icons.visible[index]) return FALSE;
	u = (float)(index % EXTRACTION_ICON_COLUMNS) / EXTRACTION_ICON_COLUMNS;
	v = (float)(index / EXTRACTION_ICON_COLUMNS) / EXTRACTION_ICON_ROWS;
	ui_overlay_picture_region(extraction_icons.serial, extraction_icons.pixels, EXTRACTION_ICON_STRIDE,
		EXTRACTION_ICON_ROWS * EXTRACTION_ICON_HEIGHT, x, y, EXTRACTION_ICON_WIDTH, EXTRACTION_ICON_HEIGHT,
		u, v, u + 1.f / EXTRACTION_ICON_COLUMNS, v + 1.f / EXTRACTION_ICON_ROWS, available ? 0xFFFFFFFF : 0xFFFFFF80);
	return TRUE;
}

boolean ui_widget_request_extraction_terminal(long player, long unit, long control, boolean store)
{
	if (local_player_count() != 1 || !ui_overlay_available() || guide_active() || forge_side.open ||
		ui_widgets_take_input()) return FALSE;
	extraction_panel.player = player;
	extraction_panel.unit = unit;
	extraction_panel.control = control;
	extraction_panel.start_at_store = store;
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
	short index;
	struct extraction_terminal_view *view = &extraction_panel.view;
	if (!extraction_terminal_read(extraction_panel.player, extraction_panel.unit, extraction_panel.control, view))
		return FALSE;
	extraction_panel.sale_count = 0;
	for (index = 0; index < view->count; index++)
		if (view->items[index].recovered)
			extraction_panel.sale_items[extraction_panel.sale_count++] = index;
	extraction_panel.icons_dirty = TRUE;
	extraction_panel.icons_requested_at = extraction_panel.icons_retry_at = system_milliseconds();
	return TRUE;
}

static void extraction_panel_tab(short tab)
{
	extraction_panel.tab = tab;
	extraction_panel.page = _extraction_page_list;
	extraction_panel.row = extraction_panel.first = 0;
	extraction_panel.message = NULL;
}

static boolean extraction_panel_in_field(void)
{
	return extraction_panel.control == NONE;
}

static short extraction_panel_tab_index(void)
{
	short index;
	if (!extraction_panel_in_field()) return extraction_panel.tab;
	for (index = 0; index < NUMBEROF(extraction_field_tab_ids); index++)
		if (extraction_field_tab_ids[index] == extraction_panel.tab) return index;
	return 0;
}

static void extraction_panel_move_to_tab(short index)
{
	extraction_panel_tab(extraction_panel_in_field() ? extraction_field_tab_ids[index] : index);
}

static short extraction_panel_supply_rows(void)
{
	/* Keep row positions stable when a delivery settles with the panel open. */
	return extraction_panel.view.supply_available ? extraction_panel.view.supply_count + 1 : 0;
}

static boolean extraction_panel_shows_carried(void)
{
	return extraction_panel.page == _extraction_page_carried || extraction_panel.tab == _extraction_tab_inventory;
}

static short extraction_panel_count(void)
{
	if (extraction_panel.page == _extraction_page_sale || extraction_panel.page == _extraction_page_purchase ||
		extraction_panel.page == _extraction_page_deploy) return 2;
	if (extraction_panel.tab == _extraction_tab_deploy) return NUMBEROF(extraction_deploy_choices);
	if (extraction_panel.page == _extraction_page_actions) return NUMBEROF(extraction_terminal_actions);
	if (extraction_panel_shows_carried())
		return extraction_panel.view.carried.count + 2 + 2 * extraction_panel.view.overshields_enabled;
	if (extraction_panel.tab == _extraction_tab_stash)
		return extraction_panel.view.count + 4 + 2 * extraction_panel.view.overshields_enabled;
	if (extraction_panel.tab == _extraction_tab_loadout) return extraction_panel.view.count;
	if (extraction_panel.tab == _extraction_tab_evac) return extraction_panel.view.ride_label[0] ? 3 : 2;
	if (extraction_panel.tab == _extraction_tab_squad) return extraction_panel.view.squad_count;
	if (extraction_panel.tab == _extraction_tab_store) return extraction_panel_supply_rows() + extraction_panel.sale_count;
	return 0;
}

static void extraction_panel_apply(enum extraction_terminal_action action, long index, short grenade)
{
	extraction_panel.message = extraction_terminal_apply(extraction_panel.player, extraction_panel.unit,
		extraction_panel.control, extraction_panel.view.generation, action, index, grenade);
	extraction_panel.page = extraction_panel.tab != _extraction_tab_inventory &&
		(action == _extraction_terminal_deposit_selected || action == _extraction_terminal_deposit_powerup) ?
		_extraction_page_carried : _extraction_page_list;
	extraction_panel.row = extraction_panel.first = 0;
	if (!extraction_panel_refresh()) extraction_panel_close();
	else if (extraction_panel.message == extraction_panel.view.supply_status) extraction_panel.message = NULL;
}

static void extraction_panel_back(void)
{
	if (extraction_panel.page == _extraction_page_carried)
	{
		extraction_panel_tab(_extraction_tab_stash);
		extraction_panel.row = 1;
	}
	else if (extraction_panel.page == _extraction_page_deploy)
		extraction_panel_tab(_extraction_tab_deploy);
	else if (extraction_panel.page == _extraction_page_purchase)
	{
		extraction_panel.page = _extraction_page_list;
		extraction_panel.row = extraction_panel.product;
	}
	else if (extraction_panel.page == _extraction_page_sale)
	{
		if (extraction_panel.tab == _extraction_tab_store)
		{
			extraction_panel.page = _extraction_page_list;
			extraction_panel.row = extraction_panel.sale_row;
		}
		else
		{
			extraction_panel.page = _extraction_page_actions;
			extraction_panel.row = 3;
		}
	}
	else if (extraction_panel.page == _extraction_page_actions)
	{
		extraction_panel.page = _extraction_page_list;
		extraction_panel.row = extraction_panel.selected + (extraction_panel.tab == _extraction_tab_stash ? 2 : 0);
	}
	else extraction_panel_close();
	extraction_panel.message = NULL;
}

static boolean extraction_panel_action_allowed(short row)
{
	struct extraction_terminal_item const *item = &extraction_panel.view.items[extraction_panel.selected];
	if (row == 3) return item->recovered;
	if (row == 6) return item->can_bank_ammo;
	if (row == 7) return item->can_refill_ammo;
	return item->available;
}

static void extraction_panel_choose(void)
{
	short row = extraction_panel.row;
	if (!VALID_INDEX(row, extraction_panel_count())) return;
	if (extraction_panel.page == _extraction_page_deploy)
	{
		if (!row) extraction_panel_apply(extraction_deploy_choices[extraction_panel.deploy_choice].action, NONE, NONE);
		else extraction_panel_back();
	}
	else if (extraction_panel.page == _extraction_page_purchase)
	{
		if (!row) extraction_panel_apply(_extraction_terminal_supply_buy, extraction_panel.product, NONE);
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
			{ _extraction_terminal_withdraw, _extraction_terminal_primary, _extraction_terminal_secondary,
			  _extraction_terminal_sell, _extraction_terminal_reserve_first, _extraction_terminal_reserve_second,
			  _extraction_terminal_bank_ammo, _extraction_terminal_refill_ammo };
		if (!extraction_panel_action_allowed(row))
		{
			extraction_panel.message = row == 3 ? "Only recovered weapons can be sold." :
				row == 6 ? "Choose a recovered weapon with spare ammo." :
				row == 7 ? "Check matching banked ammo and reserve space." : "This weapon is unavailable here.";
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
		extraction_panel.deploy_choice = row;
		extraction_panel.page = _extraction_page_deploy;
		extraction_panel.row = 1;
		extraction_panel.message = NULL;
	}
	else if (extraction_panel.tab == _extraction_tab_squad)
		extraction_panel_apply(_extraction_terminal_squad, extraction_panel.view.squads[row], NONE);
	else if (extraction_panel.tab == _extraction_tab_evac)
		extraction_panel_apply(row == 2 ? (extraction_panel.view.held_fare ?
			_extraction_terminal_cancel_ride : _extraction_terminal_book_ride) : _extraction_terminal_field_evac, row, NONE);
	else if (extraction_panel_shows_carried())
	{
		struct extraction_carried_view const *carried = &extraction_panel.view.carried;
		if (extraction_panel_in_field())
		{
			if (row < carried->count)
				extraction_panel_apply(_extraction_terminal_field_weapon, carried->items[row].object, NONE);
			else if (row >= carried->count + 2)
				extraction_panel_apply(_extraction_terminal_field_powerup, row - carried->count, NONE);
			else extraction_panel.message = "Use the native grenade controls.";
		}
		else if (row < carried->count)
			extraction_panel_apply(_extraction_terminal_deposit_selected, carried->items[row].object, NONE);
		else if (row >= carried->count + 2)
			extraction_panel_apply(_extraction_terminal_deposit_powerup, NONE, row - carried->count);
		else
			extraction_panel_apply(_extraction_terminal_deposit_selected, NONE, row - carried->count);
	}
	else if (extraction_panel.tab == _extraction_tab_store)
	{
		if (row < extraction_panel_supply_rows())
		{
			if (row == extraction_panel.view.supply_count)
				extraction_panel_apply(_extraction_terminal_supply_cancel, NONE, NONE);
			else
			{
				extraction_panel.product = row;
				extraction_panel.page = _extraction_page_purchase;
				extraction_panel.row = 1;
				extraction_panel.first = 0;
				extraction_panel.message = NULL;
			}
			return;
		}
		extraction_panel.sale_row = row;
		extraction_panel.selected = extraction_panel.sale_items[row - extraction_panel_supply_rows()];
		extraction_panel.page = _extraction_page_sale;
		extraction_panel.row = 1; /* Cancel is the safe default. */
		extraction_panel.first = 0;
		extraction_panel.message = NULL;
	}
	else if (extraction_panel.tab == _extraction_tab_stash && !row)
		extraction_panel_apply(_extraction_terminal_deposit, NONE, NONE);
	else if (extraction_panel.tab == _extraction_tab_stash && row == 1)
	{
		extraction_panel.page = _extraction_page_carried;
		extraction_panel.row = extraction_panel.first = 0;
		extraction_panel.message = NULL;
	}
	else if (extraction_panel.tab == _extraction_tab_stash && row >= extraction_panel.view.count + 2)
	{
		short type = row - extraction_panel.view.count - 2;
		extraction_panel_apply(type >= 2 ? _extraction_terminal_withdraw_powerup : _extraction_terminal_withdraw, NONE, type);
	}
	else
	{
		extraction_panel.selected = row - (extraction_panel.tab == _extraction_tab_stash ? 2 : 0);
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
		{
		short count = extraction_panel_in_field() ? NUMBEROF(extraction_field_tabs) : NUMBER_OF_EXTRACTION_TABS;
		extraction_panel_move_to_tab((extraction_panel_tab_index() + count +
			((pressed & (GUIDE_INPUT_RIGHT_BUMPER | GUIDE_INPUT_RIGHT)) ? 1 : -1)) % count);
	}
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
			for (tab = 0; tab < (extraction_panel_in_field() ? NUMBEROF(extraction_field_tabs) : NUMBER_OF_EXTRACTION_TABS); tab++)
				if (x >= extraction_panel.tab_starts[tab] && x < extraction_panel.tab_ends[tab])
				{
					extraction_panel_move_to_tab(tab);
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
	char const *previous_supply_status = view->supply_status;
	char const *status;
	short row, count;
	float y = EXTRACTION_PANEL_LIST;
	int theme;
	if (!extraction_panel.open || !ui_overlay_available() || guide_active()) return;
	if (!extraction_terminal_read_wallet(extraction_panel.player, extraction_panel.unit, extraction_panel.control, &extraction_panel.view) &&
		!extraction_panel_refresh())
	{
		extraction_panel_close();
		return;
	}
	if (previous_supply_status != view->supply_status && extraction_panel.tab == _extraction_tab_store)
		extraction_panel.message = NULL;
	status = extraction_panel.message;
	if (extraction_panel.icons_dirty && system_milliseconds() >= extraction_panel.icons_retry_at) extraction_icons_build();
	count = extraction_panel_count();
	ui_overlay_layer(4);
	theme = ui_style_theme_current();
	ui_style_theme(UI_THEME_BLUE);
	ui_style_clock((unsigned int)system_milliseconds());
	ui_style_panel(EXTRACTION_PANEL_X, EXTRACTION_PANEL_Y, EXTRACTION_PANEL_WIDTH, EXTRACTION_PANEL_HEIGHT, 1.f);
	ui_style_text(UI_TEXT_TITLE, EXTRACTION_PANEL_LEFT, EXTRACTION_PANEL_Y + 9, UI_ALIGN_LEFT,
		extraction_panel_in_field() ? "FIELD KIT" : "EXTRACTION TERMINAL");
	if (extraction_panel_in_field() && view->held_fare)
		snprintf(info, sizeof(info), "%lu CR AVAILABLE | %lu HELD", view->credits, view->held_fare);
	else
		snprintf(info, sizeof(info), "%lu CREDITS", view->credits);
	ui_style_text(UI_TEXT_HEADING, EXTRACTION_PANEL_RIGHT, EXTRACTION_PANEL_Y + 15, UI_ALIGN_RIGHT, info);
	ui_style_tabs(EXTRACTION_PANEL_LEFT, EXTRACTION_PANEL_RIGHT, EXTRACTION_PANEL_TABS, 19,
		extraction_panel_in_field() ? extraction_field_tabs : extraction_terminal_tabs,
		extraction_panel_in_field() ? NUMBEROF(extraction_field_tabs) : NUMBER_OF_EXTRACTION_TABS,
		extraction_panel_tab_index(), "Q", "E",
		extraction_panel.tab_starts, extraction_panel.tab_ends);
	if (extraction_panel.page == _extraction_page_deploy)
		snprintf(info, sizeof(info), "%s", extraction_deploy_choices[extraction_panel.deploy_choice].prompt);
	else if (extraction_panel.page == _extraction_page_purchase)
	{
		struct extraction_supply_product const *item = &view->products[extraction_panel.product];
		snprintf(info, sizeof(info), "Order %.32s for %lu credits?", item->label, item->price);
	}
	else if (extraction_panel.page == _extraction_page_sale)
		snprintf(info, sizeof(info), "Sell %.34s for %d credits?",
			view->items[extraction_panel.selected].name, GEAR_WEAPON_SALE_CREDITS);
	else if (extraction_panel.page == _extraction_page_actions)
		snprintf(info, sizeof(info), "%.28s | %d spare | %ld banked", view->items[extraction_panel.selected].name,
			view->items[extraction_panel.selected].spare, view->items[extraction_panel.selected].loose_rounds);
	else if (extraction_panel.tab == _extraction_tab_loadout || extraction_panel.tab == _extraction_tab_deploy)
		snprintf(info, sizeof(info), "%.27s / %.27s", view->primary[0] ? view->primary : "Carried gear",
			view->secondary[0] ? view->secondary : "Empty");
	else if (extraction_panel_shows_carried())
		snprintf(info, sizeof(info), "%s",
			extraction_panel_in_field() ? "Select a carried weapon or powerup" : "Choose one carried item to bank");
	else if (extraction_panel.tab == _extraction_tab_evac ||
		(extraction_panel_in_field() && extraction_panel.tab == _extraction_tab_squad))
		snprintf(info, sizeof(info), "%s", view->field_objective);
	else if (extraction_panel.tab == _extraction_tab_stash)
		snprintf(info, sizeof(info), "%d / %d weapons | %d frag | %d plasma", view->count, (int)NUMBEROF(view->items),
			view->grenades[0], view->grenades[1]);
	else if (extraction_panel.tab == _extraction_tab_report)
		snprintf(info, sizeof(info), "%s", view->report_title);
	else if (extraction_panel.tab == _extraction_tab_squad)
		snprintf(info, sizeof(info), "%s", view->squad_count ?
			"Choose a mission, then open Deploy to begin" : "No missions are assigned to this base");
	else
		snprintf(info, sizeof(info), "%s", view->supply_available ? "Order supplies or sell recovered weapons" : "Sell recovered weapons");
	ui_style_text(UI_TEXT_HEADING, EXTRACTION_PANEL_LEFT, 119, UI_ALIGN_LEFT, info);
	if (extraction_panel.tab == _extraction_tab_report)
	{
		for (row = 0; row < view->report_pages; row++)
		{
			if (extraction_icon_draw(view->report_definitions[row], EXTRACTION_PANEL_LEFT + 10, y + 5, TRUE))
				ui_style_text(UI_TEXT_LINE, EXTRACTION_PANEL_LEFT + 102, y + 9, UI_ALIGN_LEFT, view->report[row][1]);
			else
			{
				ui_style_text(UI_TEXT_LINE, EXTRACTION_PANEL_LEFT + 10, y, UI_ALIGN_LEFT, view->report[row][0]);
				ui_style_text(UI_TEXT_LINE, EXTRACTION_PANEL_LEFT + 10, y + 15, UI_ALIGN_LEFT, view->report[row][1]);
			}
			y += 35;
		}
	}

	extraction_panel.first = (short)PIN(extraction_panel.first,
		MAX(extraction_panel.row - EXTRACTION_PANEL_VISIBLE + 1, 0), extraction_panel.row);
	for (row = extraction_panel.first; row < count && row < extraction_panel.first + EXTRACTION_PANEL_VISIBLE; row++)
	{
		char const *label;
		long definition = NONE;
		boolean available = TRUE;
		details[0] = 0;
		if (extraction_panel.page == _extraction_page_deploy)
			label = row ? "Cancel" : "Confirm deployment";
		else if (extraction_panel.page == _extraction_page_purchase)
			label = row ? "Back" : "Confirm order";
		else if (extraction_panel.page == _extraction_page_sale)
			label = row ? "Cancel" : "Confirm sale";
		else if (extraction_panel.page == _extraction_page_actions)
		{
			label = extraction_terminal_actions[row];
			available = extraction_panel_action_allowed(row);
			if (row == 3) snprintf(details, sizeof(details), "+%d credits", GEAR_WEAPON_SALE_CREDITS);
		}
		else if (extraction_panel.tab == _extraction_tab_store)
		{
			if (row >= extraction_panel_supply_rows())
			{
				struct extraction_terminal_item const *item =
					&view->items[extraction_panel.sale_items[row - extraction_panel_supply_rows()]];
				label = item->name;
				definition = item->definition;
				snprintf(details, sizeof(details), "Sell +%d credits", GEAR_WEAPON_SALE_CREDITS);
			}
			else if (row == extraction_panel.view.supply_count)
			{
				label = "Cancel supply order";
				available = view->supply_owned;
			}
			else
			{
				struct extraction_supply_product const *item = &view->products[row];
				label = item->label;
				definition = view->supply_icons[row];
				available = view->credits >= item->price && !view->supply_pending;
				snprintf(details, sizeof(details), "%lu credits", item->price);
			}
		}
		else if (extraction_panel.tab == _extraction_tab_deploy)
			label = extraction_deploy_choices[row].label;
		else if (extraction_panel.tab == _extraction_tab_squad)
		{
			short squad = view->squads[row];
			label = squad == view->selected_squad ? "Leave mission" : "Accept mission";
			if (view->mission_titles[row][0])
				snprintf(details, sizeof(details), "%02d | %s", squad + 1, view->mission_titles[row]);
			else snprintf(details, sizeof(details), "Squad %02d", squad + 1);
			if (row == extraction_panel.row && !status && view->mission_briefings[row][0])
				status = view->mission_briefings[row];
		}
		else if (extraction_panel.tab == _extraction_tab_evac)
		{
			char const *reason = row == 2 ? NULL : row ? view->field_ground_reason : view->field_air_reason;
			label = row == 2 ? view->ride_label : row ? "Request ground evacuation" :
				view->field_air_ready ? "Recall aircraft" : "Call emergency aircraft";
			available = reason == NULL;
			if (reason) snprintf(details, sizeof(details), "%s", reason);
		}
		else if (extraction_panel_shows_carried() && row >= view->carried.count)
		{
			short type = row - view->carried.count;
			short carried = type == 3 ? view->carried.camouflage : type == 2 ? view->carried.overshields : view->carried.grenades[type];
			if (type < 2) definition = type ? EXTRACTION_ICON_PLASMA : EXTRACTION_ICON_FRAG;
			if (extraction_panel_in_field())
				label = type == 3 ? "Activate camouflage" : type == 2 ? "Activate overshield" : type ? "Plasma grenade" : "Frag grenade";
			else label = type == 3 ? "Deposit one camo charge" : type == 2 ? "Deposit one overshield" : type ? "Deposit one plasma grenade" : "Deposit one frag grenade";
			snprintf(details, sizeof(details), "%d carried", carried);
			available = carried > 0;
		}
		else if (extraction_panel.tab == _extraction_tab_stash && extraction_panel.page != _extraction_page_carried && row < 2)
			label = row ? "Choose equipment to deposit" : "Deposit all carried equipment";
		else if (extraction_panel.tab == _extraction_tab_stash && extraction_panel.page != _extraction_page_carried && row >= view->count + 2)
		{
			short type = row - view->count - 2;
			short banked = type == 3 ? view->camouflage : type == 2 ? view->overshields : view->grenades[type];
			if (type < 2) definition = type ? EXTRACTION_ICON_PLASMA : EXTRACTION_ICON_FRAG;
			label = type == 3 ? "Withdraw camo" : type == 2 ? "Withdraw overshield" : type ? "Withdraw plasma grenade" : "Withdraw frag grenade";
			snprintf(details, sizeof(details), "%d banked", banked);
			available = banked > 0;
		}
		else
		{
			boolean carried = extraction_panel_shows_carried();
			struct extraction_terminal_item const *item = carried ? &view->carried.items[row] :
				&view->items[row - (extraction_panel.tab == _extraction_tab_stash ? 2 : 0)];
			label = item->name;
			definition = item->definition;
			available = carried || item->available;
			if (!status && row == extraction_panel.row) status = item->name;
			snprintf(details, sizeof(details), "%d loaded / %d spare", item->loaded, item->spare);
		}
		ui_style_row(EXTRACTION_PANEL_LEFT, y, EXTRACTION_PANEL_RIGHT - EXTRACTION_PANEL_LEFT,
			EXTRACTION_PANEL_ROW - 3, row == extraction_panel.row);
		{
			float label_x = EXTRACTION_PANEL_LEFT + 10;
			if (extraction_icon_draw(definition, label_x, y + 1, available))
				label_x += EXTRACTION_ICON_WIDTH;
			ui_overlay_text(UI_FONT_MENU, 12.f, label_x, y + 5, UI_ALIGN_LEFT,
				ui_style_color(available ? UI_COLOR_NAME : UI_COLOR_LABEL), label);
		}
		if (details[0]) ui_style_text(UI_TEXT_LINE, EXTRACTION_PANEL_RIGHT - 10, y + 5, UI_ALIGN_RIGHT, details);
		y += EXTRACTION_PANEL_ROW;
	}
	if (!status && extraction_panel.tab == _extraction_tab_loadout && extraction_panel.page == _extraction_page_list)
		status = count ? "Select a weapon to assign it to a deployment slot." : "Deposit a weapon to prepare your next deployment.";
	if (extraction_panel.tab == _extraction_tab_store && extraction_panel.page == _extraction_page_list)
	{
		if (!status)
			status = view->supply_status ? view->supply_status :
				view->supply_pending ? "Faction supply flight in progress." :
				view->supply_available ? "Collect deliveries at your faction cargo pad." :
				extraction_panel_in_field() ? "No supply flight is configured for this faction." :
				"Bank a recovered weapon to sell it here.";
	}
	if (status) ui_style_text(UI_TEXT_LINE, EXTRACTION_PANEL_LEFT, EXTRACTION_PANEL_STATUS, UI_ALIGN_LEFT, status);
	if (extraction_panel.tab == _extraction_tab_report)
		ui_style_prompts(EXTRACTION_PANEL_RIGHT, EXTRACTION_PANEL_PROMPTS, 13.f, prompts + 1, 1, NULL, NULL);
	else
		ui_style_prompts(EXTRACTION_PANEL_RIGHT, EXTRACTION_PANEL_PROMPTS, 13.f, prompts, NUMBEROF(prompts), NULL, NULL);
	ui_style_theme(theme);
	ui_overlay_layer(0);
}
