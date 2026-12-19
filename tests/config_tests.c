#include "core/config.h"

int main(void)
{
    PoeAppConfig config;

    poe_config_defaults(&config);

    if (config.backend != POE_BACKEND_AUTO) {
        return 1;
    }

    if (config.language != POE_LANGUAGE_SYSTEM) {
        return 2;
    }

    if (!poe_config_is_valid(&config)) {
        return 3;
    }

    config.backend = (PoeRendererBackend)99;
    if (poe_config_is_valid(&config)) {
        return 4;
    }

    poe_config_defaults(&config);
    config.language = (PoeLanguage)99;
    if (poe_config_is_valid(&config)) {
        return 5;
    }

    if (poe_config_is_valid(NULL)) {
        return 6;
    }

    return 0;
}
