#include "core/config.h"

int main(void)
{
    PoeAppConfig config;

    poe_config_defaults(&config);

    if (config.backend != POE_BACKEND_AUTO) return 1;
    if (config.language != POE_LANGUAGE_SYSTEM) return 2;
    if (config.theme != POE_THEME_DARK) return 3;
    if (config.ui_scale != 1.0f) return 4;
    if (!poe_config_is_valid(&config)) return 5;

    config.backend = (PoeRendererBackend)99;
    if (poe_config_is_valid(&config)) return 6;

    poe_config_defaults(&config);
    config.language = (PoeLanguage)99;
    if (poe_config_is_valid(&config)) return 7;

    poe_config_defaults(&config);
    config.theme = (PoeTheme)99;
    if (poe_config_is_valid(&config)) return 8;

    poe_config_defaults(&config);
    config.ui_scale = 0.5f;
    if (poe_config_is_valid(&config)) return 9;

    if (poe_config_is_valid(NULL)) return 10;
    return 0;
}
