#include "core/config.h"

#include <string.h>
#include <stdio.h>

static int poe_config_is_boolean(int value)
{
    return value == 0 || value == 1;
}

void poe_config_defaults(PoeAppConfig *config)
{
    if (config == 0) return;
    config->backend = POE_BACKEND_AUTO;
    config->language = POE_LANGUAGE_SYSTEM;
    config->theme = POE_THEME_DARK;
    (void)snprintf(config->selected_league_id, sizeof(config->selected_league_id), "Standard");
    config->ui_scale = 1.0f;
    config->start_minimized = 0;
    config->minimize_to_tray = 1;
    config->close_to_tray = 1;
    config->always_on_top = 0;
    config->confirm_clear_history = 1;
    config->hotkeys[POE_HOTKEY_TOGGLE_WINDOW].virtual_key = 'P';
    config->hotkeys[POE_HOTKEY_TOGGLE_WINDOW].modifiers = POE_HOTKEY_MOD_CONTROL | POE_HOTKEY_MOD_SHIFT;
    config->hotkeys[POE_HOTKEY_TOGGLE_WINDOW].enabled = 1;
    config->hotkeys[POE_HOTKEY_OPEN_SETTINGS].virtual_key = 'S';
    config->hotkeys[POE_HOTKEY_OPEN_SETTINGS].modifiers = POE_HOTKEY_MOD_CONTROL | POE_HOTKEY_MOD_SHIFT;
    config->hotkeys[POE_HOTKEY_OPEN_SETTINGS].enabled = 1;
    config->hotkeys[POE_HOTKEY_TOGGLE_OVERLAY].virtual_key = 'O';
    config->hotkeys[POE_HOTKEY_TOGGLE_OVERLAY].modifiers = POE_HOTKEY_MOD_CONTROL | POE_HOTKEY_MOD_SHIFT;
    config->hotkeys[POE_HOTKEY_TOGGLE_OVERLAY].enabled = 1;
    config->overlay_enabled = 0;
    config->overlay_x = 24;
    config->overlay_y = 24;
    config->overlay_opacity = 0.90f;
    config->overlay_click_through = 0;
    config->overlay_show_item_info = 1;
    config->overlay_show_price_check = 1;
    config->overlay_show_status = 1;
}

int poe_config_hotkeys_have_conflicts(const PoeHotkey hotkeys[POE_HOTKEY_ACTION_COUNT])
{
    unsigned int left;
    unsigned int right;
    if (hotkeys == 0) return 0;
    for (left = 0; left < POE_HOTKEY_ACTION_COUNT; ++left) {
        if (!hotkeys[left].enabled) continue;
        for (right = left + 1; right < POE_HOTKEY_ACTION_COUNT; ++right) {
            if (hotkeys[right].enabled &&
                hotkeys[left].virtual_key == hotkeys[right].virtual_key &&
                hotkeys[left].modifiers == hotkeys[right].modifiers) return 1;
        }
    }
    return 0;
}

int poe_config_is_valid(const PoeAppConfig *config)
{
    if (config == 0) return 0;
    if (config->backend < POE_BACKEND_AUTO || config->backend > POE_BACKEND_VULKAN) return 0;
    if (config->language < POE_LANGUAGE_SYSTEM || config->language > POE_LANGUAGE_RUSSIAN) return 0;
    if (config->theme < POE_THEME_DARK || config->theme > POE_THEME_LIGHT) return 0;
    if (config->selected_league_id[0] == '\0' ||
        memchr(config->selected_league_id, '\0', sizeof(config->selected_league_id)) == NULL) return 0;
    if (!(config->ui_scale >= 0.75f && config->ui_scale <= 1.50f)) return 0;
    if (!(config->overlay_opacity >= 0.25f && config->overlay_opacity <= 1.0f)) return 0;
    if (config->overlay_x < -10000 || config->overlay_x > 10000 ||
        config->overlay_y < -10000 || config->overlay_y > 10000) return 0;
    {
        unsigned int index;
        for (index = 0; index < POE_HOTKEY_ACTION_COUNT; ++index) {
            const PoeHotkey *hotkey = &config->hotkeys[index];
            if (!poe_config_is_boolean(hotkey->enabled)) return 0;
            if ((hotkey->modifiers & ~(POE_HOTKEY_MOD_ALT | POE_HOTKEY_MOD_CONTROL | POE_HOTKEY_MOD_SHIFT | POE_HOTKEY_MOD_WINDOWS)) != 0) return 0;
            if (hotkey->enabled && (hotkey->virtual_key == 0 || hotkey->virtual_key > 255 || hotkey->modifiers == 0)) return 0;
        }
        if (poe_config_hotkeys_have_conflicts(config->hotkeys)) return 0;
    }
    if (!poe_config_is_boolean(config->start_minimized) ||
        !poe_config_is_boolean(config->minimize_to_tray) ||
        !poe_config_is_boolean(config->close_to_tray) ||
        !poe_config_is_boolean(config->always_on_top) ||
        !poe_config_is_boolean(config->confirm_clear_history) ||
        !poe_config_is_boolean(config->overlay_enabled) ||
        !poe_config_is_boolean(config->overlay_click_through) ||
        !poe_config_is_boolean(config->overlay_show_item_info) ||
        !poe_config_is_boolean(config->overlay_show_price_check) ||
        !poe_config_is_boolean(config->overlay_show_status)) return 0;
    return 1;
}
