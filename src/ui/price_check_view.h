#ifndef POE_PRICE_CHECK_VIEW_H
#define POE_PRICE_CHECK_VIEW_H

#include <stddef.h>
#include "application/application.h"
#include <nuklear.h>

typedef enum PoePriceCheckPage {
    POE_PRICE_CHECK_PAGE_PRICE = 0,
    POE_PRICE_CHECK_PAGE_SEARCH,
    POE_PRICE_CHECK_PAGE_RECENT,
    POE_PRICE_CHECK_PAGE_SETTINGS
} PoePriceCheckPage;

typedef enum PoeSettingsPage {
    POE_SETTINGS_PAGE_GENERAL = 0,
    POE_SETTINGS_PAGE_APPEARANCE,
    POE_SETTINGS_PAGE_WINDOW,
    POE_SETTINGS_PAGE_OVERLAY,
    POE_SETTINGS_PAGE_HOTKEYS,
    POE_SETTINGS_PAGE_DATA,
    POE_SETTINGS_PAGE_DIAGNOSTICS
} PoeSettingsPage;

typedef void (*PoePriceCheckHotkeyCaptureCallback)(void *user_data, int active);
typedef int (*PoePriceCheckPasteCallback)(void *user_data, char *destination, size_t destination_capacity);

typedef struct PoePriceCheckView {
    struct nk_context *context;
    PoeApplicationState *application;
    char item_text[POE_ITEM_TEXT_CAPACITY];
    char search_text[160];
    char status_text[256];
    PoeItemRarity search_rarity;
    PoePriceCheckPage active_page;
    PoeSettingsPage settings_page;
    int hotkey_capture_action;
    PoeTheme theme;
    float scale;
    int confirm_clear_history;
    struct nk_vec2 base_window_padding;
    struct nk_vec2 base_window_spacing;
    struct nk_vec2 base_button_padding;
    struct nk_vec2 base_edit_padding;
    struct nk_vec2 base_combo_padding;
    struct nk_vec2 base_property_padding;
    PoePriceCheckPasteCallback paste_callback;
    void *paste_user_data;
    PoePriceCheckHotkeyCaptureCallback hotkey_capture_callback;
    void *hotkey_capture_user_data;
} PoePriceCheckView;

void poe_price_check_view_init(PoePriceCheckView *view, struct nk_context *context);
void poe_price_check_view_set_application(PoePriceCheckView *view, PoeApplicationState *application);
void poe_price_check_view_set_scale(PoePriceCheckView *view, float scale);
void poe_price_check_view_set_theme(PoePriceCheckView *view, PoeTheme theme);
void poe_price_check_view_set_paste_callback(PoePriceCheckView *view, PoePriceCheckPasteCallback callback, void *user_data);
void poe_price_check_view_set_hotkey_capture_callback(PoePriceCheckView *view, PoePriceCheckHotkeyCaptureCallback callback, void *user_data);
void poe_price_check_view_handle_key(PoePriceCheckView *view, unsigned int virtual_key, int control_down);
int poe_price_check_view_capture_hotkey(PoePriceCheckView *view, unsigned int virtual_key, unsigned int modifiers);
void poe_price_check_view_cancel_hotkey_capture(PoePriceCheckView *view);
void poe_price_check_view_build(PoePriceCheckView *view, int width, int height);

#endif
