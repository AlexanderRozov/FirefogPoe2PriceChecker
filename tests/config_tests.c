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
    if (!poe_config_is_valid(&config)) return 10;

    config.always_on_top = 2;
    if (poe_config_is_valid(&config)) return 11;
    poe_config_defaults(&config);
    config.close_to_tray = -1;
    if (poe_config_is_valid(&config)) return 12;

    poe_config_defaults(&config);
    config.backend = (PoeRendererBackend)99;
    if (poe_config_is_valid(&config)) return 13;

    poe_config_defaults(&config);
    config.language = (PoeLanguage)99;
    if (poe_config_is_valid(&config)) return 14;

    poe_config_defaults(&config);
    config.theme = (PoeTheme)99;
    if (poe_config_is_valid(&config)) return 15;

    poe_config_defaults(&config);
    config.ui_scale = 0.5f;
    if (poe_config_is_valid(&config)) return 16;

    if (poe_config_is_valid(NULL)) return 17;
    return 0;
}
