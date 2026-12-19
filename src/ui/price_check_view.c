#include "ui/price_check_view.h"

#include <stdio.h>
#include <string.h>
#include <windows.h>
#include <shellapi.h>

#define POE_COLOR_WINDOW nk_rgb(23, 25, 29)
#define POE_COLOR_PANEL nk_rgb(32, 35, 41)
#define POE_COLOR_RAISED nk_rgb(40, 45, 52)
#define POE_COLOR_INPUT nk_rgb(18, 20, 24)
#define POE_COLOR_BORDER nk_rgb(56, 62, 71)
#define POE_COLOR_TEXT nk_rgb(229, 231, 235)
#define POE_COLOR_SECONDARY nk_rgb(161, 167, 176)
#define POE_COLOR_MUTED nk_rgb(115, 123, 134)
#define POE_COLOR_ACCENT nk_rgb(201, 154, 69)
#define POE_COLOR_ACCENT_HOVER nk_rgb(217, 173, 92)

static float poe_ui_px(const PoePriceCheckView *view, float value)
{
    return value * (view->scale > 0.1f ? view->scale : 1.0f);
}

static struct nk_color poe_ui_secondary_color(const PoePriceCheckView *view)
{
    return view->theme == POE_THEME_LIGHT ? nk_rgb(83, 91, 102) : POE_COLOR_SECONDARY;
}

static struct nk_color poe_ui_muted_color(const PoePriceCheckView *view)
{
    return view->theme == POE_THEME_LIGHT ? nk_rgb(112, 120, 130) : POE_COLOR_MUTED;
}

static void poe_ui_apply_theme(struct nk_context *context, PoeTheme theme)
{
    struct nk_color colors[NK_COLOR_COUNT];
    struct nk_color window = theme == POE_THEME_LIGHT ? nk_rgb(245, 246, 248) : POE_COLOR_WINDOW;
    struct nk_color panel = theme == POE_THEME_LIGHT ? nk_rgb(232, 235, 239) : POE_COLOR_PANEL;
    struct nk_color raised = theme == POE_THEME_LIGHT ? nk_rgb(220, 224, 230) : POE_COLOR_RAISED;
    struct nk_color input = theme == POE_THEME_LIGHT ? nk_rgb(255, 255, 255) : POE_COLOR_INPUT;
    struct nk_color border = theme == POE_THEME_LIGHT ? nk_rgb(195, 201, 209) : POE_COLOR_BORDER;
    struct nk_color text = theme == POE_THEME_LIGHT ? nk_rgb(34, 38, 44) : POE_COLOR_TEXT;
    struct nk_color secondary = theme == POE_THEME_LIGHT ? nk_rgb(83, 91, 102) : POE_COLOR_SECONDARY;
    struct nk_color muted = theme == POE_THEME_LIGHT ? nk_rgb(112, 120, 130) : POE_COLOR_MUTED;
    int color_index;

    /* Nuklear 4.13.4 does not expose nk_default_color_style as public API. */
    for (color_index = 0; color_index < NK_COLOR_COUNT; ++color_index)
        colors[color_index] = nk_rgb(40, 43, 49);
    colors[NK_COLOR_TEXT] = text;
    colors[NK_COLOR_WINDOW] = window;
    colors[NK_COLOR_HEADER] = panel;
    colors[NK_COLOR_BORDER] = border;
    colors[NK_COLOR_BUTTON] = raised;
    colors[NK_COLOR_BUTTON_HOVER] = POE_COLOR_ACCENT_HOVER;
    colors[NK_COLOR_BUTTON_ACTIVE] = POE_COLOR_ACCENT;
    colors[NK_COLOR_TOGGLE] = panel;
    colors[NK_COLOR_TOGGLE_HOVER] = raised;
    colors[NK_COLOR_TOGGLE_CURSOR] = POE_COLOR_ACCENT;
    colors[NK_COLOR_SELECT] = raised;
    colors[NK_COLOR_SELECT_ACTIVE] = POE_COLOR_ACCENT;
    colors[NK_COLOR_SLIDER] = panel;
    colors[NK_COLOR_SLIDER_CURSOR] = POE_COLOR_ACCENT;
    colors[NK_COLOR_SLIDER_CURSOR_HOVER] = POE_COLOR_ACCENT_HOVER;
    colors[NK_COLOR_SLIDER_CURSOR_ACTIVE] = POE_COLOR_ACCENT;
    colors[NK_COLOR_PROPERTY] = input;
    colors[NK_COLOR_EDIT] = input;
    colors[NK_COLOR_EDIT_CURSOR] = text;
    colors[NK_COLOR_COMBO] = panel;
    colors[NK_COLOR_CHART] = panel;
    colors[NK_COLOR_CHART_COLOR] = POE_COLOR_ACCENT;
    colors[NK_COLOR_CHART_COLOR_HIGHLIGHT] = POE_COLOR_ACCENT_HOVER;
    colors[NK_COLOR_SCROLLBAR] = input;
    colors[NK_COLOR_SCROLLBAR_CURSOR] = muted;
    colors[NK_COLOR_SCROLLBAR_CURSOR_HOVER] = secondary;
    colors[NK_COLOR_SCROLLBAR_CURSOR_ACTIVE] = POE_COLOR_ACCENT;
    colors[NK_COLOR_TAB_HEADER] = panel;
    nk_style_from_table(context, colors);
}

static void poe_ui_dispatch(PoePriceCheckView *view, PoeApplicationIntent *intent)
{
    if (view->application == NULL) return;
    (void)poe_application_dispatch(view->application, intent);
    (void)snprintf(view->status_text, sizeof(view->status_text), "%s", view->application->status);
}

static nk_bool poe_ui_primary_button(struct nk_context *context, const char *label)
{
    nk_bool clicked;
    (void)nk_style_push_style_item(context, &context->style.button.normal, nk_style_item_color(POE_COLOR_ACCENT));
    (void)nk_style_push_style_item(context, &context->style.button.hover, nk_style_item_color(POE_COLOR_ACCENT_HOVER));
    (void)nk_style_push_style_item(context, &context->style.button.active, nk_style_item_color(POE_COLOR_ACCENT_HOVER));
    (void)nk_style_push_color(context, &context->style.button.text_normal, POE_COLOR_WINDOW);
    (void)nk_style_push_color(context, &context->style.button.text_hover, POE_COLOR_WINDOW);
    (void)nk_style_push_color(context, &context->style.button.text_active, POE_COLOR_WINDOW);
    clicked = nk_button_label(context, label);
    (void)nk_style_pop_color(context);
    (void)nk_style_pop_color(context);
    (void)nk_style_pop_color(context);
    (void)nk_style_pop_style_item(context);
    (void)nk_style_pop_style_item(context);
    (void)nk_style_pop_style_item(context);
    return clicked;
}

static void poe_ui_build_navigation(PoePriceCheckView *view)
{
    static const char *labels[] = { "Price Check", "Item Search", "Recent Checks", "Settings" };
    int index;
    nk_layout_row_dynamic(view->context, poe_ui_px(view, 38.0f), 4);
    for (index = 0; index < 4; ++index) {
        nk_bool selected = (nk_bool)(view->active_page == (PoePriceCheckPage)index);
        if (nk_selectable_label(view->context, labels[index], NK_TEXT_CENTERED, &selected)) {
            if (view->active_page == POE_PRICE_CHECK_PAGE_SETTINGS && index != POE_PRICE_CHECK_PAGE_SETTINGS)
                poe_price_check_view_cancel_hotkey_capture(view);
            view->active_page = (PoePriceCheckPage)index;
        }
    }
}

static void poe_ui_build_league_selector(PoePriceCheckView *view)
{
    PoeApplicationState *application = view->application;
    const PoeLeagueCatalog *catalog;
    const char *selected_label;
    size_t selected_index = 0;
    size_t index;
    if (application == NULL) return;
    if (!poe_league_catalog_validate(&application->league_catalog)) {
        nk_layout_row_begin(view->context, NK_DYNAMIC, poe_ui_px(view, 30.0f), 2);
        nk_layout_row_push(view->context, 0.72f);
        nk_label_colored(view->context,
            application->league_catalog_state < 0
                ? "League catalog unavailable — keeping the saved league."
                : "Loading available leagues...",
            NK_TEXT_LEFT, poe_ui_muted_color(view));
        nk_layout_row_push(view->context, 0.28f);
        if (application->league_catalog_state != 0 &&
            nk_button_label(view->context, "Refresh"))
            application->league_refresh_requested = 1;
        nk_layout_row_end(view->context);
        return;
    }

    if (application->league_catalog_state != 1) {
        nk_layout_row_dynamic(view->context, poe_ui_px(view, 20.0f), 1);
        nk_label_colored(view->context,
            application->league_catalog_state < 0
                ? "Refresh failed — showing the last successful league catalog."
                : "Refreshing league catalog — showing cached leagues.",
            NK_TEXT_LEFT, poe_ui_muted_color(view));
    }
    catalog = &application->league_catalog;
    selected_label = application->settings.selected_league_id;
    for (index = 0; index < catalog->count; ++index) {
        if (strcmp(catalog->entries[index].id, application->settings.selected_league_id) == 0) {
            selected_index = index;
            selected_label = catalog->entries[index].name;
            break;
        }
    }
    nk_layout_row_begin(view->context, NK_DYNAMIC, poe_ui_px(view, 34.0f), 2);
    nk_layout_row_push(view->context, 0.18f);
    nk_label(view->context, "LEAGUE", NK_TEXT_LEFT);
    nk_layout_row_push(view->context, 0.82f);
    if (nk_combo_begin_label(view->context, selected_label,
            nk_vec2(poe_ui_px(view, 260.0f), poe_ui_px(view, 240.0f)))) {
        nk_layout_row_dynamic(view->context, poe_ui_px(view, 28.0f), 1);
        for (index = 0; index < catalog->count; ++index) {
            if (nk_combo_item_label(view->context, catalog->entries[index].name, NK_TEXT_LEFT)) {
                PoeApplicationIntent intent;
                memset(&intent, 0, sizeof(intent));
                intent.type = POE_INTENT_UPDATE_SETTINGS;
                intent.data.settings = application->settings;
                (void)snprintf(intent.data.settings.selected_league_id,
                    sizeof(intent.data.settings.selected_league_id), "%s",
                    catalog->entries[index].id);
                poe_ui_dispatch(view, &intent);
                nk_combo_close(view->context);
                break;
            }
        }
        nk_combo_end(view->context);
    }
    nk_layout_row_end(view->context);
    if (application->league_catalog_state != 0) {
        nk_layout_row_dynamic(view->context, poe_ui_px(view, 28.0f), 1);
        if (nk_button_label(view->context, "Refresh league list"))
            application->league_refresh_requested = 1;
    }
    if (selected_index == 0 && strcmp(catalog->entries[0].id,
            application->settings.selected_league_id) != 0) {
        nk_layout_row_dynamic(view->context, poe_ui_px(view, 20.0f), 1);
        nk_label_colored(view->context,
            "The saved league is not in the current economy catalog. Select an available league.",
            NK_TEXT_LEFT, poe_ui_muted_color(view));
    }
}

static int poe_ui_open_trade_site(const char *league_id)
{
    static const char hex[] = "0123456789ABCDEF";
    char encoded_league[POE_LEAGUE_ID_CAPACITY * 3];
    char url[512];
    size_t source_index;
    size_t target_index = 0;
    HINSTANCE result;
    if (league_id == NULL || league_id[0] == '\0') league_id = "Standard";
    for (source_index = 0; league_id[source_index] != '\0'; ++source_index) {
        unsigned char value = (unsigned char)league_id[source_index];
        if ((value >= 'A' && value <= 'Z') || (value >= 'a' && value <= 'z') ||
            (value >= '0' && value <= '9') || value == '-' || value == '_' ||
            value == '.' || value == '~') {
            encoded_league[target_index++] = (char)value;
        } else {
            encoded_league[target_index++] = '%';
            encoded_league[target_index++] = hex[value >> 4];
            encoded_league[target_index++] = hex[value & 0x0F];
        }
    }
    encoded_league[target_index] = '\0';
    if (snprintf(url, sizeof(url),
            "https://pathofexile2.com/trade/search/poe2/%s",
            encoded_league) < 0) return 0;
    result = ShellExecuteA(NULL, "open", url, NULL, NULL, SW_SHOWNORMAL);
    return (INT_PTR)result > 32;
}

static void poe_ui_build_price_page(PoePriceCheckView *view)
{
    struct nk_context *context = view->context;
    PoeApplicationIntent intent;
    poe_ui_build_league_selector(view);
    nk_layout_row_dynamic(context, poe_ui_px(view, 22.0f), 1);
    nk_label(context, "ITEM DESCRIPTION", NK_TEXT_LEFT);
    nk_layout_row_dynamic(context, poe_ui_px(view, 160.0f), 1);
    (void)nk_edit_string_zero_terminated(context,
        (nk_flags)NK_EDIT_BOX | (nk_flags)NK_EDIT_MULTILINE,
        view->item_text, (int)sizeof(view->item_text), nk_filter_default);

    nk_layout_row_begin(context, NK_DYNAMIC, poe_ui_px(view, 38.0f), 3);
    nk_layout_row_push(context, 0.46f);
    if (poe_ui_primary_button(context, "Check Item")) {
        memset(&intent, 0, sizeof(intent));
        intent.type = POE_INTENT_CHECK_ITEM;
        intent.data.item_text = view->item_text;
        poe_ui_dispatch(view, &intent);
    }
    nk_layout_row_push(context, 0.27f);
    if (nk_button_label(context, "Paste")) {
        if (view->paste_callback != NULL &&
            view->paste_callback(view->paste_user_data, view->item_text, sizeof(view->item_text)))
            (void)snprintf(view->status_text, sizeof(view->status_text), "Item text pasted from clipboard.");
        else
            (void)snprintf(view->status_text, sizeof(view->status_text), "Clipboard does not contain text.");
    }
    nk_layout_row_push(context, 0.27f);
    if (nk_button_label(context, "Clear")) {
        view->item_text[0] = '\0';
        (void)snprintf(view->status_text, sizeof(view->status_text), "Input cleared.");
    }
    nk_layout_row_end(context);

    nk_layout_row_dynamic(context, poe_ui_px(view, 32.0f), 1);
    if (nk_button_label(context, "Open selected league on official Trade site")) {
        const char *league_id = view->application != NULL
            ? view->application->settings.selected_league_id : "Standard";
        (void)snprintf(view->status_text, sizeof(view->status_text),
            "%s", poe_ui_open_trade_site(league_id)
                ? "Opened the official Trade website. Complete the search manually."
                : "Could not open the official Trade website.");
    }

    nk_layout_row_dynamic(context, poe_ui_px(view, 32.0f), 1);
    nk_label_colored(context, view->status_text, NK_TEXT_LEFT, poe_ui_secondary_color(view));
    nk_layout_row_dynamic(context, poe_ui_px(view, 25.0f), 1);
    nk_label(context, "PARSED ITEM", NK_TEXT_LEFT);
    nk_layout_row_dynamic(context, poe_ui_px(view, 74.0f), 1);
    if (nk_group_begin(context, "parsed-item-preview", NK_WINDOW_BORDER)) {
        PoeItem parsed;
        if (poe_item_parse(&parsed, view->item_text)) {
            char line[256];
            (void)snprintf(line, sizeof(line), "%s", parsed.name);
            nk_label(context, line, NK_TEXT_LEFT);
            if (parsed.has_item_level) {
                (void)snprintf(line, sizeof(line), "%s  |  %s  |  Item Level %d",
                    parsed.base_type, poe_item_rarity_name(parsed.rarity), parsed.item_level);
            } else {
                (void)snprintf(line, sizeof(line), "%s  |  %s",
                    parsed.base_type, poe_item_rarity_name(parsed.rarity));
            }
            nk_label_colored(context, line, NK_TEXT_LEFT, poe_ui_secondary_color(view));
        } else {
            nk_label_colored(context, "The parsed item preview will appear here.", NK_TEXT_LEFT, poe_ui_muted_color(view));
        }
        nk_group_end(context);
    }
}

static void poe_ui_build_search_page(PoePriceCheckView *view)
{
    struct nk_context *context = view->context;
    PoeApplicationIntent intent;
    size_t index;
    size_t matches = 0;
    static const char *rarity_labels[] = { "All rarities", "Normal", "Magic", "Rare", "Unique" };

    nk_layout_row_dynamic(context, poe_ui_px(view, 24.0f), 1);
    nk_label(context, "SEARCH YOUR RECENTLY CHECKED ITEMS", NK_TEXT_LEFT);
    nk_layout_row_begin(context, NK_DYNAMIC, poe_ui_px(view, 34.0f), 2);
    nk_layout_row_push(context, 0.68f);
    (void)nk_edit_string_zero_terminated(context, NK_EDIT_FIELD, view->search_text,
        (int)sizeof(view->search_text), nk_filter_default);
    nk_layout_row_push(context, 0.32f);
    if (nk_combo_begin_label(context, rarity_labels[(int)view->search_rarity], nk_vec2(poe_ui_px(view, 180.0f), poe_ui_px(view, 180.0f)))) {
        nk_layout_row_dynamic(context, poe_ui_px(view, 28.0f), 1);
        for (index = 0; index < 5; ++index) {
            if (nk_combo_item_label(context, rarity_labels[index], NK_TEXT_LEFT)) {
                view->search_rarity = (PoeItemRarity)index;
                nk_combo_close(context);
                break;
            }
        }
        nk_combo_end(context);
    }
    nk_layout_row_end(context);

    memset(&intent, 0, sizeof(intent));
    intent.type = POE_INTENT_SEARCH_ITEMS;
    (void)snprintf(intent.data.search.text, sizeof(intent.data.search.text), "%s", view->search_text);
    intent.data.search.rarity = view->search_rarity;
    if (view->application != NULL) (void)poe_application_dispatch(view->application, &intent);

    nk_layout_row_dynamic(context, poe_ui_px(view, 24.0f), 1);
    nk_label_colored(context, "Local history only — connect a trade/catalog provider for market-wide search.",
        NK_TEXT_LEFT, poe_ui_muted_color(view));

    nk_layout_row_dynamic(context, poe_ui_px(view, 250.0f), 1);
    if (nk_group_begin(context, "item-search-results", NK_WINDOW_BORDER | NK_WINDOW_SCROLL_AUTO_HIDE)) {
        if (view->application != NULL) {
            for (index = 0; index < view->application->search_match_count; ++index) {
                size_t recent_index = 0;
                const PoeRecentCheck *entry = poe_application_search_result_at(
                    view->application, index, &recent_index);
                char label[384];
                if (entry == NULL) continue;
                ++matches;
                (void)snprintf(label, sizeof(label), "%s  —  %s  (%s)",
                    entry->item.name, entry->item.base_type, poe_item_rarity_name(entry->item.rarity));
                if (nk_button_label(context, label)) {
                    PoeApplicationIntent open_intent;
                    memset(&open_intent, 0, sizeof(open_intent));
                    open_intent.type = POE_INTENT_OPEN_RECENT_ITEM;
                    open_intent.data.recent_index = recent_index;
                    poe_ui_dispatch(view, &open_intent);
                    if (view->application->has_selected_item)
                        (void)snprintf(view->item_text, sizeof(view->item_text), "%s",
                            view->application->selected_item.raw_text);
                    view->active_page = POE_PRICE_CHECK_PAGE_PRICE;
                }
            }
        }
        if (matches == 0) nk_label_colored(context, "No matching items in local history.", NK_TEXT_LEFT, poe_ui_muted_color(view));
        nk_group_end(context);
    }
    {
        char result_summary[80];
        (void)snprintf(result_summary, sizeof(result_summary), "%zu local match(es)", matches);
        nk_layout_row_dynamic(context, poe_ui_px(view, 22.0f), 1);
        nk_label_colored(context, result_summary, NK_TEXT_LEFT, poe_ui_muted_color(view));
    }
}

static void poe_ui_build_recent_page(PoePriceCheckView *view)
{
    struct nk_context *context = view->context;
    size_t index;
    PoeApplicationIntent intent;

    nk_layout_row_begin(context, NK_DYNAMIC, poe_ui_px(view, 34.0f), 2);
    nk_layout_row_push(context, 0.72f);
    nk_label(context, "RECENT ITEM CHECKS", NK_TEXT_LEFT);
    nk_layout_row_push(context, 0.28f);
    if (!view->confirm_clear_history && nk_button_label(context, "Clear History")) {
        if (view->application != NULL && view->application->settings.confirm_clear_history) {
            view->confirm_clear_history = 1;
        } else {
            memset(&intent, 0, sizeof(intent));
            intent.type = POE_INTENT_CLEAR_RECENT;
            poe_ui_dispatch(view, &intent);
        }
    }
    nk_layout_row_end(context);

    if (view->confirm_clear_history) {
        nk_layout_row_begin(context, NK_DYNAMIC, poe_ui_px(view, 34.0f), 2);
        nk_layout_row_push(context, 0.5f);
        if (poe_ui_primary_button(context, "Confirm Clear")) {
            memset(&intent, 0, sizeof(intent));
            intent.type = POE_INTENT_CLEAR_RECENT;
            poe_ui_dispatch(view, &intent);
            view->confirm_clear_history = 0;
        }
        nk_layout_row_push(context, 0.5f);
        if (nk_button_label(context, "Cancel")) view->confirm_clear_history = 0;
        nk_layout_row_end(context);
    }

    nk_layout_row_dynamic(context, poe_ui_px(view, 300.0f), 1);
    if (nk_group_begin(context, "recent-check-list", NK_WINDOW_BORDER | NK_WINDOW_SCROLL_AUTO_HIDE)) {
        if (view->application == NULL || view->application->recent_count == 0) {
            nk_label_colored(context, "No saved checks yet.", NK_TEXT_LEFT, poe_ui_muted_color(view));
        } else {
            for (index = 0; index < view->application->recent_count; ++index) {
                const PoeRecentCheck *entry = poe_application_recent_at(view->application, index);
                char label[384];
                if (entry == NULL) continue;
                (void)snprintf(label, sizeof(label), "%s  |  %s  |  %s",
                    entry->item.name, entry->item.base_type, poe_item_rarity_name(entry->item.rarity));
                if (nk_button_label(context, label)) {
                    intent.type = POE_INTENT_OPEN_RECENT_ITEM;
                    intent.data.recent_index = index;
                    poe_ui_dispatch(view, &intent);
                    if (view->application->has_selected_item)
                        (void)snprintf(view->item_text, sizeof(view->item_text), "%s",
                            view->application->selected_item.raw_text);
                    view->active_page = POE_PRICE_CHECK_PAGE_PRICE;
                }
            }
        }
        nk_group_end(context);
    }
    nk_layout_row_dynamic(context, poe_ui_px(view, 26.0f), 1);
    nk_label_colored(context, "The last 32 checks are saved locally and restored when the application starts.",
        NK_TEXT_LEFT, poe_ui_muted_color(view));
}

static void poe_ui_format_virtual_key(unsigned int virtual_key, char *destination, size_t capacity)
{
    if (destination == NULL || capacity == 0) return;
    if ((virtual_key >= 'A' && virtual_key <= 'Z') ||
        (virtual_key >= '0' && virtual_key <= '9')) {
        (void)snprintf(destination, capacity, "%c", (char)virtual_key);
        return;
    }
    if (virtual_key >= 0x70 && virtual_key <= 0x87) {
        (void)snprintf(destination, capacity, "F%u", virtual_key - 0x6Fu);
        return;
    }
    switch (virtual_key) {
    case 0x09: (void)snprintf(destination, capacity, "Tab"); break;
    case 0x0D: (void)snprintf(destination, capacity, "Enter"); break;
    case 0x20: (void)snprintf(destination, capacity, "Space"); break;
    case 0x21: (void)snprintf(destination, capacity, "Page Up"); break;
    case 0x22: (void)snprintf(destination, capacity, "Page Down"); break;
    case 0x23: (void)snprintf(destination, capacity, "End"); break;
    case 0x24: (void)snprintf(destination, capacity, "Home"); break;
    case 0x25: (void)snprintf(destination, capacity, "Left"); break;
    case 0x26: (void)snprintf(destination, capacity, "Up"); break;
    case 0x27: (void)snprintf(destination, capacity, "Right"); break;
    case 0x28: (void)snprintf(destination, capacity, "Down"); break;
    case 0x2D: (void)snprintf(destination, capacity, "Insert"); break;
    case 0x2E: (void)snprintf(destination, capacity, "Delete"); break;
    default: (void)snprintf(destination, capacity, "VK %u", virtual_key); break;
    }
}

static void poe_ui_settings_navigation(PoePriceCheckView *view)
{
    static const char *labels[] = {
        "General", "Appearance", "Window", "Overlay", "Hotkeys", "Data", "Diagnostics"
    };
    int index;
    nk_layout_row_dynamic(view->context, poe_ui_px(view, 32.0f), 7);
    for (index = 0; index < 7; ++index) {
        nk_bool selected = (nk_bool)(view->settings_page == (PoeSettingsPage)index);
        if (nk_selectable_label(view->context, labels[index], NK_TEXT_CENTERED, &selected)) {
            if (index != POE_SETTINGS_PAGE_HOTKEYS)
                poe_price_check_view_cancel_hotkey_capture(view);
            view->settings_page = (PoeSettingsPage)index;
        }
    }
}

static void poe_ui_settings_heading(PoePriceCheckView *view, const char *heading, const char *description)
{
    nk_layout_row_dynamic(view->context, poe_ui_px(view, 30.0f), 1);
    nk_label(view->context, heading, NK_TEXT_LEFT);
    nk_layout_row_dynamic(view->context, poe_ui_px(view, 42.0f), 1);
    nk_label_colored(view->context, description, NK_TEXT_LEFT, poe_ui_secondary_color(view));
}

static void poe_ui_build_settings_page(PoePriceCheckView *view)
{
    struct nk_context *context = view->context;
    PoeApplicationIntent intent;
    PoeAppConfig settings;
    nk_bool changed = nk_false;
    int language;
    int theme;
    nk_bool start_minimized, minimize_to_tray, close_to_tray, always_on_top, confirm_clear_history;
    PoeHotkey hotkeys[POE_HOTKEY_ACTION_COUNT];
    nk_bool overlay_enabled, overlay_click_through, overlay_show_item_info, overlay_show_price_check, overlay_show_status;
    int overlay_x, overlay_y;
    float overlay_opacity;

    if (view->application == NULL) return;
    settings = view->application->settings;
    language = (int)settings.language;
    theme = (int)settings.theme;
    start_minimized = (nk_bool)settings.start_minimized;
    minimize_to_tray = (nk_bool)settings.minimize_to_tray;
    close_to_tray = (nk_bool)settings.close_to_tray;
    always_on_top = (nk_bool)settings.always_on_top;
    confirm_clear_history = (nk_bool)settings.confirm_clear_history;
    memcpy(hotkeys, settings.hotkeys, sizeof(hotkeys));
    overlay_enabled = (nk_bool)settings.overlay_enabled;
    overlay_x = settings.overlay_x;
    overlay_y = settings.overlay_y;
    overlay_opacity = settings.overlay_opacity;
    overlay_click_through = (nk_bool)settings.overlay_click_through;
    overlay_show_item_info = (nk_bool)settings.overlay_show_item_info;
    overlay_show_price_check = (nk_bool)settings.overlay_show_price_check;
    overlay_show_status = (nk_bool)settings.overlay_show_status;

    poe_ui_settings_navigation(view);
    nk_layout_row_dynamic(context, poe_ui_px(view, 8.0f), 1);
    nk_spacing(context, 1);

    switch (view->settings_page) {
    case POE_SETTINGS_PAGE_GENERAL:
        poe_ui_settings_heading(view, "GENERAL", "Application language and startup-independent behavior.");
        nk_layout_row_begin(context, NK_DYNAMIC, poe_ui_px(view, 36.0f), 2);
        nk_layout_row_push(context, 0.38f);
        nk_label(context, "Language", NK_TEXT_LEFT);
        nk_layout_row_push(context, 0.62f);
        if (nk_combo_begin_label(context,
                language == POE_LANGUAGE_RUSSIAN ? "Russian" :
                language == POE_LANGUAGE_ENGLISH ? "English" : "System default",
                nk_vec2(poe_ui_px(view, 190.0f), poe_ui_px(view, 120.0f)))) {
            nk_layout_row_dynamic(context, poe_ui_px(view, 28.0f), 1);
            if (nk_combo_item_label(context, "System default", NK_TEXT_LEFT)) { language = POE_LANGUAGE_SYSTEM; changed = nk_true; }
            if (nk_combo_item_label(context, "English", NK_TEXT_LEFT)) { language = POE_LANGUAGE_ENGLISH; changed = nk_true; }
            if (nk_combo_item_label(context, "Russian", NK_TEXT_LEFT)) { language = POE_LANGUAGE_RUSSIAN; changed = nk_true; }
            nk_combo_end(context);
        }
        nk_layout_row_end(context);
        nk_layout_row_dynamic(context, poe_ui_px(view, 42.0f), 1);
        nk_label_colored(context, "The language preference is saved. Translation resources are not connected yet.",
            NK_TEXT_LEFT, poe_ui_muted_color(view));
        break;

    case POE_SETTINGS_PAGE_APPEARANCE:
        poe_ui_settings_heading(view, "APPEARANCE", "Theme and interface scale. Display metrics also follow monitor DPI.");
        nk_layout_row_begin(context, NK_DYNAMIC, poe_ui_px(view, 36.0f), 2);
        nk_layout_row_push(context, 0.38f);
        nk_label(context, "Theme", NK_TEXT_LEFT);
        nk_layout_row_push(context, 0.62f);
        if (nk_combo_begin_label(context, theme == POE_THEME_LIGHT ? "Light" : "Dark",
                nk_vec2(poe_ui_px(view, 190.0f), poe_ui_px(view, 80.0f)))) {
            nk_layout_row_dynamic(context, poe_ui_px(view, 28.0f), 1);
            if (nk_combo_item_label(context, "Dark", NK_TEXT_LEFT)) { theme = POE_THEME_DARK; changed = nk_true; }
            if (nk_combo_item_label(context, "Light", NK_TEXT_LEFT)) { theme = POE_THEME_LIGHT; changed = nk_true; }
            nk_combo_end(context);
        }
        nk_layout_row_end(context);
        nk_layout_row_begin(context, NK_DYNAMIC, poe_ui_px(view, 36.0f), 2);
        nk_layout_row_push(context, 0.38f);
        nk_label(context, "Interface scale", NK_TEXT_LEFT);
        nk_layout_row_push(context, 0.62f);
        if (nk_property_float(context, "Scale", 0.75f, &settings.ui_scale, 1.50f, 0.05f, 0.01f))
            changed = nk_true;
        nk_layout_row_end(context);
        break;

    case POE_SETTINGS_PAGE_WINDOW:
        poe_ui_settings_heading(view, "WINDOW", "Notification-area behavior and window z-order.");
        nk_layout_row_dynamic(context, poe_ui_px(view, 30.0f), 1);
        if (nk_checkbox_label(context, "Start minimized to tray (next launch)", &start_minimized)) changed = nk_true;
        nk_layout_row_dynamic(context, poe_ui_px(view, 30.0f), 1);
        if (nk_checkbox_label(context, "Minimize window to tray", &minimize_to_tray)) changed = nk_true;
        nk_layout_row_dynamic(context, poe_ui_px(view, 30.0f), 1);
        if (nk_checkbox_label(context, "Close button hides to tray", &close_to_tray)) changed = nk_true;
        nk_layout_row_dynamic(context, poe_ui_px(view, 30.0f), 1);
        if (nk_checkbox_label(context, "Keep window above other windows", &always_on_top)) changed = nk_true;
        break;

    case POE_SETTINGS_PAGE_OVERLAY:
        poe_ui_settings_heading(view, "OVERLAY", "Configure the always-on-top companion panel.");
        nk_layout_row_dynamic(context, poe_ui_px(view, 30.0f), 1);
        if (nk_checkbox_label(context, "Enable overlay", &overlay_enabled)) changed = nk_true;
        nk_layout_row_dynamic(context, poe_ui_px(view, 30.0f), 1);
        if (nk_checkbox_label(context, "Click-through (do not intercept mouse input)", &overlay_click_through)) changed = nk_true;
        nk_layout_row_dynamic(context, poe_ui_px(view, 28.0f), 1);
        nk_label(context, "Overlay position (screen coordinates)", NK_TEXT_LEFT);
        nk_layout_row_begin(context, NK_DYNAMIC, poe_ui_px(view, 36.0f), 2);
        nk_layout_row_push(context, 0.5f);
        if (nk_property_int(context, "X", -10000, &overlay_x, 10000, 10, 1.0f)) changed = nk_true;
        nk_layout_row_push(context, 0.5f);
        if (nk_property_int(context, "Y", -10000, &overlay_y, 10000, 10, 1.0f)) changed = nk_true;
        nk_layout_row_end(context);
        nk_layout_row_dynamic(context, poe_ui_px(view, 28.0f), 1);
        nk_label(context, "Opacity", NK_TEXT_LEFT);
        nk_layout_row_dynamic(context, poe_ui_px(view, 36.0f), 1);
        if (nk_property_float(context, "Opacity", 0.25f, &overlay_opacity, 1.0f, 0.05f, 0.01f)) changed = nk_true;
        nk_layout_row_dynamic(context, poe_ui_px(view, 28.0f), 1);
        nk_label(context, "Visible elements", NK_TEXT_LEFT);
        nk_layout_row_dynamic(context, poe_ui_px(view, 30.0f), 1);
        if (nk_checkbox_label(context, "Item information", &overlay_show_item_info)) changed = nk_true;
        nk_layout_row_dynamic(context, poe_ui_px(view, 30.0f), 1);
        if (nk_checkbox_label(context, "Price check panel", &overlay_show_price_check)) changed = nk_true;
        nk_layout_row_dynamic(context, poe_ui_px(view, 30.0f), 1);
        if (nk_checkbox_label(context, "Status and notifications", &overlay_show_status)) changed = nk_true;
        nk_layout_row_dynamic(context, poe_ui_px(view, 48.0f), 1);
        nk_label_colored(context, "The overlay is a separate layered Win32 window. Drag it to reposition when click-through is disabled.", NK_TEXT_LEFT, poe_ui_muted_color(view));
        break;

    case POE_SETTINGS_PAGE_HOTKEYS: {
        static const char *action_names[POE_HOTKEY_ACTION_COUNT] = {
            "Show / hide application", "Open Settings", "Show / hide overlay"
        };
        unsigned int index;
        poe_ui_settings_heading(view, "HOTKEYS", "Global shortcuts. Click a binding and press a key combination.");
        for (index = 0; index < POE_HOTKEY_ACTION_COUNT; ++index) {
            char binding_label[96];
            PoeHotkey *binding = &hotkeys[index];
            char key_buffer[16];
            size_t position = 0;
            nk_bool enabled = (nk_bool)binding->enabled;
            if ((binding->modifiers & POE_HOTKEY_MOD_CONTROL) != 0) { memcpy(binding_label + position, "Ctrl + ", 7); position += 7; }
            if ((binding->modifiers & POE_HOTKEY_MOD_ALT) != 0) { memcpy(binding_label + position, "Alt + ", 6); position += 6; }
            if ((binding->modifiers & POE_HOTKEY_MOD_SHIFT) != 0) { memcpy(binding_label + position, "Shift + ", 8); position += 8; }
            if ((binding->modifiers & POE_HOTKEY_MOD_WINDOWS) != 0) { memcpy(binding_label + position, "Win + ", 6); position += 6; }
            poe_ui_format_virtual_key(binding->virtual_key, key_buffer, sizeof(key_buffer));
            (void)snprintf(binding_label + position, sizeof(binding_label) - position, "%s", key_buffer);
            nk_layout_row_dynamic(context, poe_ui_px(view, 26.0f), 1);
            nk_label(context, action_names[index], NK_TEXT_LEFT);
            nk_layout_row_begin(context, NK_DYNAMIC, poe_ui_px(view, 34.0f), 3);
            nk_layout_row_push(context, 0.18f);
            if (nk_checkbox_label(context, "On", &enabled)) { binding->enabled = (int)enabled; changed = nk_true; }
            nk_layout_row_push(context, 0.52f);
            if (nk_button_label(context, view->hotkey_capture_action == (int)index
                    ? "Press keys..." : binding_label)) {
                view->hotkey_capture_action = (int)index;
                if (view->hotkey_capture_callback != NULL)
                    view->hotkey_capture_callback(view->hotkey_capture_user_data, 1);
            }
            nk_layout_row_push(context, 0.30f);
            if (view->hotkey_capture_action == (int)index)
                nk_label_colored(context, "Waiting...", NK_TEXT_LEFT, poe_ui_secondary_color(view));
            else
                nk_label(context, "Click to rebind", NK_TEXT_LEFT);
            nk_layout_row_end(context);
        }
        if (poe_config_hotkeys_have_conflicts(hotkeys)) {
            nk_layout_row_dynamic(context, poe_ui_px(view, 32.0f), 1);
            nk_label_colored(context, "Conflict: two actions use the same combination.",
                NK_TEXT_LEFT, nk_rgb(230, 90, 80));
        }
        nk_layout_row_dynamic(context, poe_ui_px(view, 32.0f), 1);
        nk_layout_row_dynamic(context, poe_ui_px(view, 26.0f), 1);
        nk_label_colored(context, view->status_text, NK_TEXT_LEFT, poe_ui_secondary_color(view));
        nk_layout_row_dynamic(context, poe_ui_px(view, 32.0f), 1);
        nk_label_colored(context,
            "Windows may reject a shortcut already registered by another application. Registration errors appear in the status line.",
            NK_TEXT_LEFT, poe_ui_muted_color(view));
        break;
    }

    case POE_SETTINGS_PAGE_DATA:
        poe_ui_settings_heading(view, "DATA", "Local application data. No game files are read by this page.");
        nk_layout_row_dynamic(context, poe_ui_px(view, 30.0f), 1);
        nk_label(context, "Recent checks retained: up to 32", NK_TEXT_LEFT);
        nk_layout_row_dynamic(context, poe_ui_px(view, 30.0f), 1);
        if (nk_checkbox_label(context, "Confirm before clearing recent checks", &confirm_clear_history))
            changed = nk_true;
        nk_layout_row_dynamic(context, poe_ui_px(view, 54.0f), 1);
        nk_label_colored(context, "Settings: %APPDATA%\\Firefog\\Poe2PriceChecker\\settings.ini",
            NK_TEXT_LEFT, poe_ui_muted_color(view));
        nk_layout_row_dynamic(context, poe_ui_px(view, 24.0f), 1);
        nk_label_colored(context, "History is stored locally in history.bin.", NK_TEXT_LEFT, poe_ui_muted_color(view));
        break;

    case POE_SETTINGS_PAGE_DIAGNOSTICS:
        poe_ui_settings_heading(view, "DIAGNOSTICS", "Runtime diagnostics and support information.");
        nk_layout_row_dynamic(context, poe_ui_px(view, 30.0f), 1);
        nk_label(context, "Renderer: Direct3D 12", NK_TEXT_LEFT);
        nk_layout_row_dynamic(context, poe_ui_px(view, 30.0f), 1);
        nk_label(context, "Graphics API: DXGI flip-model swap chain", NK_TEXT_LEFT);
        nk_layout_row_dynamic(context, poe_ui_px(view, 54.0f), 1);
        nk_label_colored(context,
            "Persistent file logging, an in-app error viewer and log retention controls are not implemented yet.",
            NK_TEXT_LEFT, poe_ui_muted_color(view));
        nk_layout_row_dynamic(context, poe_ui_px(view, 30.0f), 1);
        nk_label(context, "Configuration folder: %APPDATA%\\Firefog\\Poe2PriceChecker",
            NK_TEXT_LEFT);
        break;

    default:
        view->settings_page = POE_SETTINGS_PAGE_GENERAL;
        break;
    }

    if (changed) {
        settings.language = (PoeLanguage)language;
        settings.theme = (PoeTheme)theme;
        settings.start_minimized = (int)start_minimized;
        settings.minimize_to_tray = (int)minimize_to_tray;
        settings.close_to_tray = (int)close_to_tray;
        settings.always_on_top = (int)always_on_top;
        settings.confirm_clear_history = (int)confirm_clear_history;
        memcpy(settings.hotkeys, hotkeys, sizeof(hotkeys));
        settings.overlay_enabled = (int)overlay_enabled;
        settings.overlay_x = overlay_x;
        settings.overlay_y = overlay_y;
        settings.overlay_opacity = overlay_opacity;
        settings.overlay_click_through = (int)overlay_click_through;
        settings.overlay_show_item_info = (int)overlay_show_item_info;
        settings.overlay_show_price_check = (int)overlay_show_price_check;
        settings.overlay_show_status = (int)overlay_show_status;
        memset(&intent, 0, sizeof(intent));
        intent.type = POE_INTENT_UPDATE_SETTINGS;
        intent.data.settings = settings;
        poe_ui_dispatch(view, &intent);
        poe_price_check_view_set_theme(view, settings.theme);
    }
}

void poe_price_check_view_init(PoePriceCheckView *view, struct nk_context *context)
{
    if (view == NULL) return;
    memset(view, 0, sizeof(*view));
    view->context = context;
    view->scale = 1.0f;
    view->hotkey_capture_action = -1;
    view->search_rarity = POE_ITEM_RARITY_UNKNOWN;
    (void)snprintf(view->status_text, sizeof(view->status_text), "Ready. Paste an item description to begin.");
    if (context != NULL) {
        poe_ui_apply_theme(context, view->theme);
        view->base_window_padding = context->style.window.padding;
        view->base_window_spacing = context->style.window.spacing;
        view->base_button_padding = context->style.button.padding;
        view->base_edit_padding = context->style.edit.padding;
        view->base_combo_padding = context->style.combo.button_padding;
        view->base_property_padding = context->style.property.padding;
    }
}

void poe_price_check_view_set_application(PoePriceCheckView *view, PoeApplicationState *application)
{
    if (view == NULL) return;
    view->application = application;
    if (application != NULL) poe_price_check_view_set_theme(view, application->settings.theme);
}

void poe_price_check_view_set_theme(PoePriceCheckView *view, PoeTheme theme)
{
    if (view == NULL || (theme != POE_THEME_DARK && theme != POE_THEME_LIGHT)) return;
    view->theme = theme;
    if (view->context != NULL) poe_ui_apply_theme(view->context, theme);
}

void poe_price_check_view_set_scale(PoePriceCheckView *view, float scale)
{
    if (view == NULL || scale < 0.5f || scale > 6.0f) return;
    view->scale = scale;
    if (view->context != NULL) {
        float factor = scale;
        view->context->style.window.padding = nk_vec2(
            view->base_window_padding.x * factor, view->base_window_padding.y * factor);
        view->context->style.window.spacing = nk_vec2(
            view->base_window_spacing.x * factor, view->base_window_spacing.y * factor);
        view->context->style.button.padding = nk_vec2(
            view->base_button_padding.x * factor, view->base_button_padding.y * factor);
        view->context->style.edit.padding = nk_vec2(
            view->base_edit_padding.x * factor, view->base_edit_padding.y * factor);
        view->context->style.combo.button_padding = nk_vec2(
            view->base_combo_padding.x * factor, view->base_combo_padding.y * factor);
        view->context->style.property.padding = nk_vec2(
            view->base_property_padding.x * factor, view->base_property_padding.y * factor);
    }
}

void poe_price_check_view_set_paste_callback(PoePriceCheckView *view,
    PoePriceCheckPasteCallback callback, void *user_data)
{
    if (view == NULL) return;
    view->paste_callback = callback;
    view->paste_user_data = user_data;
}

void poe_price_check_view_set_hotkey_capture_callback(PoePriceCheckView *view,
    PoePriceCheckHotkeyCaptureCallback callback, void *user_data)
{
    if (view == NULL) return;
    view->hotkey_capture_callback = callback;
    view->hotkey_capture_user_data = user_data;
}

void poe_price_check_view_cancel_hotkey_capture(PoePriceCheckView *view)
{
    if (view == NULL || view->hotkey_capture_action < 0) return;
    view->hotkey_capture_action = -1;
    if (view->hotkey_capture_callback != NULL)
        view->hotkey_capture_callback(view->hotkey_capture_user_data, 0);
    (void)snprintf(view->status_text, sizeof(view->status_text), "Shortcut capture cancelled.");
}

int poe_price_check_view_capture_hotkey(PoePriceCheckView *view, unsigned int virtual_key, unsigned int modifiers)
{
    PoeApplicationIntent intent;
    PoeAppConfig settings;
    PoeHotkey candidate;
    if (view == NULL || view->hotkey_capture_action < 0 ||
        view->hotkey_capture_action >= POE_HOTKEY_ACTION_COUNT) return 0;
    if (virtual_key == 0x1B) {
        poe_price_check_view_cancel_hotkey_capture(view);
        return 1;
    }
    if (virtual_key == 0x10 || virtual_key == 0x11 || virtual_key == 0x12 ||
        virtual_key == 0x5B || virtual_key == 0x5C) return 1;
    if (virtual_key == 0 || virtual_key > 255) return 1;
    if (modifiers == 0) {
        (void)snprintf(view->status_text, sizeof(view->status_text), "Use at least one modifier: Ctrl, Alt, Shift or Win.");
        return 1;
    }
    if (view->application == NULL) return 1;
    settings = view->application->settings;
    candidate.virtual_key = virtual_key;
    candidate.modifiers = modifiers;
    candidate.enabled = settings.hotkeys[view->hotkey_capture_action].enabled;
    settings.hotkeys[view->hotkey_capture_action] = candidate;
    if (poe_config_hotkeys_have_conflicts(settings.hotkeys)) {
        (void)snprintf(view->status_text, sizeof(view->status_text), "Shortcut conflict: this combination is already assigned.");
        return 1;
    }
    if (!poe_config_is_valid(&settings)) {
        (void)snprintf(view->status_text, sizeof(view->status_text), "Invalid shortcut combination.");
        return 1;
    }
    memset(&intent, 0, sizeof(intent));
    intent.type = POE_INTENT_UPDATE_SETTINGS;
    intent.data.settings = settings;
    poe_ui_dispatch(view, &intent);
    view->hotkey_capture_action = -1;
    if (view->hotkey_capture_callback != NULL)
        view->hotkey_capture_callback(view->hotkey_capture_user_data, 0);
    (void)snprintf(view->status_text, sizeof(view->status_text), "Shortcut updated. Windows registration will be refreshed.");
    return 1;
}

void poe_price_check_view_handle_key(PoePriceCheckView *view, unsigned int virtual_key, int control_down)
{
    if (view == NULL || !control_down) return;
    if (virtual_key >= '1' && virtual_key <= '4')
        view->active_page = (PoePriceCheckPage)(virtual_key - '1');
}

void poe_price_check_view_build(PoePriceCheckView *view, int width, int height)
{
    struct nk_context *context;
    if (view == NULL || view->context == NULL || width <= 0 || height <= 0) return;
    context = view->context;

    if (nk_begin(context, "Firefog PoE2 Price Checker",
        nk_rect(0.0f, 0.0f, (float)width, (float)height), NK_WINDOW_NO_SCROLLBAR)) {
        nk_layout_row_dynamic(context, poe_ui_px(view, 34.0f), 1);
        nk_label(context, "FIREF0G  /  PATH OF EXILE 2", NK_TEXT_LEFT);
        nk_layout_row_dynamic(context, poe_ui_px(view, 22.0f), 1);
        nk_label_colored(context, "Market companion  •  Item parsing  •  Local history",
            NK_TEXT_LEFT, poe_ui_secondary_color(view));
        nk_layout_row_dynamic(context, poe_ui_px(view, 12.0f), 1);
        nk_spacing(context, 1);
        poe_ui_build_navigation(view);

        nk_layout_row_dynamic(context, (float)height - poe_ui_px(view, 126.0f), 1);
        if (nk_group_begin(context, "page-content", NK_WINDOW_BORDER | NK_WINDOW_SCROLL_AUTO_HIDE)) {
            switch (view->active_page) {
            case POE_PRICE_CHECK_PAGE_PRICE: poe_ui_build_price_page(view); break;
            case POE_PRICE_CHECK_PAGE_SEARCH: poe_ui_build_search_page(view); break;
            case POE_PRICE_CHECK_PAGE_RECENT: poe_ui_build_recent_page(view); break;
            case POE_PRICE_CHECK_PAGE_SETTINGS: poe_ui_build_settings_page(view); break;
            default: view->active_page = POE_PRICE_CHECK_PAGE_PRICE; break;
            }
            nk_group_end(context);
        }
        nk_layout_row_dynamic(context, poe_ui_px(view, 22.0f), 1);
        nk_label_colored(context, view->application != NULL ? view->application->status : view->status_text,
            NK_TEXT_LEFT, poe_ui_muted_color(view));
    }
    nk_end(context);
}
