#include "core/config.h"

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
    config->ui_scale = 1.0f;
    config->start_minimized = 0;
    config->minimize_to_tray = 1;
    config->close_to_tray = 1;
    config->always_on_top = 0;
    config->confirm_clear_history = 1;
}

int poe_config_is_valid(const PoeAppConfig *config)
{
    if (config == 0) return 0;
    if (config->backend < POE_BACKEND_AUTO || config->backend > POE_BACKEND_VULKAN) return 0;
    if (config->language < POE_LANGUAGE_SYSTEM || config->language > POE_LANGUAGE_RUSSIAN) return 0;
    if (config->theme < POE_THEME_DARK || config->theme > POE_THEME_LIGHT) return 0;
    if (!(config->ui_scale >= 0.75f && config->ui_scale <= 1.50f)) return 0;
    if (!poe_config_is_boolean(config->start_minimized) ||
        !poe_config_is_boolean(config->minimize_to_tray) ||
        !poe_config_is_boolean(config->close_to_tray) ||
        !poe_config_is_boolean(config->always_on_top) ||
        !poe_config_is_boolean(config->confirm_clear_history)) return 0;
    return 1;
}
