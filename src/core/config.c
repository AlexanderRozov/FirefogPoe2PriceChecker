#include "core/config.h"

void poe_config_defaults(PoeAppConfig *config)
{
    if (config == 0) return;
    config->backend = POE_BACKEND_AUTO;
    config->language = POE_LANGUAGE_SYSTEM;
    config->theme = POE_THEME_DARK;
    config->ui_scale = 1.0f;
}

int poe_config_is_valid(const PoeAppConfig *config)
{
    if (config == 0) return 0;
    if (config->backend < POE_BACKEND_AUTO || config->backend > POE_BACKEND_VULKAN) return 0;
    if (config->language < POE_LANGUAGE_SYSTEM || config->language > POE_LANGUAGE_RUSSIAN) return 0;
    if (config->theme < POE_THEME_DARK || config->theme > POE_THEME_LIGHT) return 0;
    if (!(config->ui_scale >= 0.75f && config->ui_scale <= 1.50f)) return 0;
    return 1;
}
