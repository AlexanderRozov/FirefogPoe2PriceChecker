#include "core/config.h"

int main(void)
{
    PoeAppConfig config;

    poe_config_defaults(&config);
    if (config.backend != POE_BACKEND_AUTO) return 1;
    if (config.language != POE_LANGUAGE_SYSTEM) return 2;
    if (config.theme != POE_THEME_DARK) return 3;
    if (config.ui_scale != 1.0f) return 4;
    if (config.start_minimized != 0) return 5;
    if (config.minimize_to_tray != 1) return 6;
    if (config.close_to_tray != 1) return 7;
    if (config.always_on_top != 0) return 8;
    if (config.confirm_clear_history != 1) return 9;
    if (config.hotkeys[POE_HOTKEY_TOGGLE_WINDOW].virtual_key != 'P') return 10;
    if (config.hotkeys[POE_HOTKEY_OPEN_SETTINGS].virtual_key != 'S') return 11;
    if (config.hotkeys[POE_HOTKEY_TOGGLE_OVERLAY].virtual_key != 'O') return 27;
    if (config.overlay_enabled != 0 || config.overlay_x != 24 || config.overlay_y != 24) return 12;
    if (config.overlay_opacity < 0.89f || config.overlay_opacity > 0.91f) return 13;
    if (!poe_config_is_valid(&config)) return 14;

    config.always_on_top = 2;
    if (poe_config_is_valid(&config)) return 15;
    poe_config_defaults(&config);
    config.close_to_tray = -1;
    if (poe_config_is_valid(&config)) return 16;
    poe_config_defaults(&config);
    config.backend = (PoeRendererBackend)99;
    if (poe_config_is_valid(&config)) return 17;
    poe_config_defaults(&config);
    config.language = (PoeLanguage)99;
    if (poe_config_is_valid(&config)) return 18;
    poe_config_defaults(&config);
    config.theme = (PoeTheme)99;
    if (poe_config_is_valid(&config)) return 19;
    poe_config_defaults(&config);
    config.ui_scale = 0.5f;
    if (poe_config_is_valid(&config)) return 20;
    if (poe_config_is_valid(NULL)) return 21;

    poe_config_defaults(&config);
    config.hotkeys[POE_HOTKEY_OPEN_SETTINGS] = config.hotkeys[POE_HOTKEY_TOGGLE_WINDOW];
    if (!poe_config_hotkeys_have_conflicts(config.hotkeys)) return 22;
    if (poe_config_is_valid(&config)) return 23;

    poe_config_defaults(&config);
    config.hotkeys[POE_HOTKEY_TOGGLE_WINDOW].modifiers = 0;
    if (poe_config_is_valid(&config)) return 24;

    poe_config_defaults(&config);
    config.overlay_opacity = 1.5f;
    if (poe_config_is_valid(&config)) return 25;
    poe_config_defaults(&config);
    config.overlay_click_through = 2;
    if (poe_config_is_valid(&config)) return 26;
    return 0;
}
