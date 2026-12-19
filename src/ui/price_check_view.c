#include "ui/price_check_view.h"

#include <stdio.h>
#include <string.h>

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

static void poe_price_check_apply_style(struct nk_context *context)
{
    struct nk_color colors[NK_COLOR_COUNT];

    memcpy(colors, nk_default_color_style, sizeof(colors));
    colors[NK_COLOR_TEXT] = POE_COLOR_TEXT;
    colors[NK_COLOR_WINDOW] = POE_COLOR_WINDOW;
    colors[NK_COLOR_HEADER] = POE_COLOR_PANEL;
    colors[NK_COLOR_BORDER] = POE_COLOR_BORDER;
    colors[NK_COLOR_BUTTON] = POE_COLOR_RAISED;
    colors[NK_COLOR_BUTTON_HOVER] = POE_COLOR_ACCENT_HOVER;
    colors[NK_COLOR_BUTTON_ACTIVE] = POE_COLOR_ACCENT;
    colors[NK_COLOR_TOGGLE] = POE_COLOR_PANEL;
    colors[NK_COLOR_TOGGLE_HOVER] = POE_COLOR_RAISED;
    colors[NK_COLOR_TOGGLE_CURSOR] = POE_COLOR_ACCENT;
    colors[NK_COLOR_SELECT] = POE_COLOR_RAISED;
    colors[NK_COLOR_SELECT_ACTIVE] = POE_COLOR_ACCENT;
    colors[NK_COLOR_SLIDER] = POE_COLOR_PANEL;
    colors[NK_COLOR_SLIDER_CURSOR] = POE_COLOR_ACCENT;
    colors[NK_COLOR_SLIDER_CURSOR_HOVER] = POE_COLOR_ACCENT_HOVER;
    colors[NK_COLOR_SLIDER_CURSOR_ACTIVE] = POE_COLOR_ACCENT;
    colors[NK_COLOR_PROPERTY] = POE_COLOR_INPUT;
    colors[NK_COLOR_EDIT] = POE_COLOR_INPUT;
    colors[NK_COLOR_EDIT_CURSOR] = POE_COLOR_TEXT;
    colors[NK_COLOR_COMBO] = POE_COLOR_PANEL;
    colors[NK_COLOR_CHART] = POE_COLOR_PANEL;
    colors[NK_COLOR_CHART_COLOR] = POE_COLOR_ACCENT;
    colors[NK_COLOR_CHART_COLOR_HIGHLIGHT] = POE_COLOR_ACCENT_HOVER;
    colors[NK_COLOR_SCROLLBAR] = POE_COLOR_INPUT;
    colors[NK_COLOR_SCROLLBAR_CURSOR] = POE_COLOR_MUTED;
    colors[NK_COLOR_SCROLLBAR_CURSOR_HOVER] = POE_COLOR_SECONDARY;
    colors[NK_COLOR_SCROLLBAR_CURSOR_ACTIVE] = POE_COLOR_ACCENT;
    colors[NK_COLOR_TAB_HEADER] = POE_COLOR_PANEL;

    nk_style_from_table(context, colors);
}

static void poe_price_check_build_navigation(PoePriceCheckView *view)
{
    static const char *labels[] = {
        "Price Check",
        "Item Search",
        "Recent Checks",
        "Settings"
    };
    int index;

    nk_layout_row_dynamic(view->context, 38.0f, 4);
    for (index = 0; index < (int)(sizeof(labels) / sizeof(labels[0])); ++index) {
        nk_bool selected = (nk_bool)(view->active_page == (PoePriceCheckPage)index);
        if (nk_selectable_label(
                view->context,
                labels[index],
                NK_TEXT_CENTERED,
                &selected)) {
            view->active_page = (PoePriceCheckPage)index;
        }
    }
}

static int poe_price_check_has_item_text(const char *text)
{
    const unsigned char *character = (const unsigned char *)text;

    if (character == NULL) {
        return 0;
    }

    while (*character != '\0') {
        if (*character != ' ' &&
            *character != '\t' &&
            *character != '\r' &&
            *character != '\n' &&
            *character != '\v' &&
            *character != '\f') {
            return 1;
        }
        ++character;
    }

    return 0;
}

static nk_bool poe_price_check_primary_button(
    struct nk_context *context,
    const char *label)
{
    (void)nk_style_push_style_item(
        context,
        &context->style.button.normal,
        nk_style_item_color(POE_COLOR_ACCENT));
    (void)nk_style_push_style_item(
        context,
        &context->style.button.hover,
        nk_style_item_color(POE_COLOR_ACCENT_HOVER));
    (void)nk_style_push_style_item(
        context,
        &context->style.button.active,
        nk_style_item_color(POE_COLOR_ACCENT_HOVER));
    (void)nk_style_push_color(
        context,
        &context->style.button.text_normal,
        POE_COLOR_WINDOW);
    (void)nk_style_push_color(
        context,
        &context->style.button.text_hover,
        POE_COLOR_WINDOW);
    (void)nk_style_push_color(
        context,
        &context->style.button.text_active,
        POE_COLOR_WINDOW);

    nk_bool clicked = nk_button_label(context, label);

    (void)nk_style_pop_color(context);
    (void)nk_style_pop_color(context);
    (void)nk_style_pop_color(context);
    (void)nk_style_pop_style_item(context);
    (void)nk_style_pop_style_item(context);
    (void)nk_style_pop_style_item(context);
    return clicked;
}

static void poe_price_check_build_price_page(PoePriceCheckView *view)
{
    struct nk_context *context = view->context;

    nk_layout_row_dynamic(context, 24.0f, 1);
    nk_label(context, "ITEM DESCRIPTION", NK_TEXT_LEFT);

    nk_layout_row_dynamic(context, 180.0f, 1);
    (void)nk_edit_string_zero_terminated(
        context,
        NK_EDIT_BOX | NK_EDIT_MULTILINE,
        view->item_text,
        (int)sizeof(view->item_text),
        nk_filter_default);

    nk_layout_row_begin(context, NK_STATIC, 40.0f, 3);
    nk_layout_row_push(context, 150.0f);
    if (poe_price_check_primary_button(context, "Check Price")) {
        if (!poe_price_check_has_item_text(view->item_text)) {
            (void)snprintf(
                view->status_text,
                sizeof(view->status_text),
                "Enter an item description first.");
        } else {
            view->has_checked_item = 1;
            (void)snprintf(
                view->status_text,
                sizeof(view->status_text),
                "Item captured. Pricing provider is not connected yet.");
        }
    }

    nk_layout_row_push(context, 90.0f);
    if (nk_button_label(context, "Paste")) {
        if (view->paste_callback != NULL &&
            view->paste_callback(
                view->paste_user_data,
                view->item_text,
                sizeof(view->item_text))) {
            (void)snprintf(
                view->status_text,
                sizeof(view->status_text),
                "Item text pasted from clipboard.");
        } else {
            (void)snprintf(
                view->status_text,
                sizeof(view->status_text),
                "Clipboard does not contain text.");
        }
    }

    nk_layout_row_push(context, 90.0f);
    if (nk_button_label(context, "Clear")) {
        view->item_text[0] = '\0';
        view->has_checked_item = 0;
        (void)snprintf(view->status_text, sizeof(view->status_text), "Input cleared.");
    }
    nk_layout_row_end(context);

    nk_layout_row_dynamic(context, 30.0f, 1);
    nk_label_colored(context, view->status_text, NK_TEXT_LEFT, POE_COLOR_SECONDARY);

    nk_layout_row_dynamic(context, 26.0f, 1);
    nk_label(context, "PRICE ESTIMATE", NK_TEXT_LEFT);

    nk_layout_row_dynamic(context, 68.0f, 1);
    if (nk_group_begin(
            context,
            "price-result",
            NK_WINDOW_BORDER | NK_WINDOW_NO_SCROLLBAR)) {
        nk_label_wrap(
            context,
            view->has_checked_item
                ? "No estimate available. The market service is not connected."
                : "No item checked yet.");
        nk_group_end(context);
    }
}

static void poe_price_check_build_placeholder_page(
    PoePriceCheckView *view,
    const char *heading,
    const char *description)
{
    nk_layout_row_dynamic(view->context, 28.0f, 1);
    nk_label(view->context, heading, NK_TEXT_LEFT);

    nk_layout_row_dynamic(view->context, 64.0f, 1);
    nk_label_wrap(view->context, description);
}

void poe_price_check_view_init(
    PoePriceCheckView *view,
    struct nk_context *context)
{
    if (view == NULL) {
        return;
    }

    memset(view, 0, sizeof(*view));
    view->context = context;
    (void)snprintf(
        view->status_text,
        sizeof(view->status_text),
        "Ready. Paste an item description to begin.");

    if (context != NULL) {
        poe_price_check_apply_style(context);
    }
}

void poe_price_check_view_set_paste_callback(
    PoePriceCheckView *view,
    PoePriceCheckPasteCallback callback,
    void *user_data)
{
    if (view == NULL) {
        return;
    }

    view->paste_callback = callback;
    view->paste_user_data = user_data;
}

void poe_price_check_view_build(
    PoePriceCheckView *view,
    int width,
    int height)
{
    struct nk_context *context;

    if (view == NULL || view->context == NULL || width <= 0 || height <= 0) {
        return;
    }

    context = view->context;
    if (nk_begin(
            context,
            "Firefog PoE2 Price Checker",
            nk_rect(0.0f, 0.0f, (float)width, (float)height),
            NK_WINDOW_NO_SCROLLBAR)) {
        nk_layout_row_dynamic(context, 34.0f, 1);
        nk_label(context, "PRICE CHECK", NK_TEXT_LEFT);

        nk_layout_row_dynamic(context, 24.0f, 1);
        nk_label_colored(
            context,
            "A compact market companion for Path of Exile 2.",
            NK_TEXT_LEFT,
            POE_COLOR_SECONDARY);

        nk_layout_row_dynamic(context, 12.0f, 1);
        nk_spacing(context, 1);

        poe_price_check_build_navigation(view);

        nk_layout_row_dynamic(
            context,
            height > 150 ? (float)(height - 150) : 120.0f,
            1);

        if (nk_group_begin(
                context,
                "page-content",
                NK_WINDOW_BORDER | NK_WINDOW_NO_SCROLLBAR)) {
            if (view->active_page == POE_PRICE_CHECK_PAGE_PRICE) {
                poe_price_check_build_price_page(view);
            } else if (view->active_page == POE_PRICE_CHECK_PAGE_SEARCH) {
                poe_price_check_build_placeholder_page(
                    view,
                    "ITEM SEARCH",
                    "Search by item name and category. The search provider is not connected yet.");
            } else if (view->active_page == POE_PRICE_CHECK_PAGE_RECENT) {
                poe_price_check_build_placeholder_page(
                    view,
                    "RECENT CHECKS",
                    "Previously checked items will appear here when history storage is implemented.");
            } else {
                poe_price_check_build_placeholder_page(
                    view,
                    "SETTINGS",
                    "Language, renderer and cache settings will be available here.");
            }
            nk_group_end(context);
        }
    }
    nk_end(context);
}
