#ifndef POE_CORE_CONFIG_H
#define POE_CORE_CONFIG_H

typedef enum PoeRendererBackend {
    POE_BACKEND_AUTO = 0,
    POE_BACKEND_D3D12,
    POE_BACKEND_VULKAN
} PoeRendererBackend;

typedef enum PoeLanguage {
    POE_LANGUAGE_SYSTEM = 0,
    POE_LANGUAGE_ENGLISH,
    POE_LANGUAGE_RUSSIAN
} PoeLanguage;

typedef enum PoeTheme {
    POE_THEME_DARK = 0,
    POE_THEME_LIGHT
} PoeTheme;

typedef struct PoeAppConfig {
    PoeRendererBackend backend;
    PoeLanguage language;
    PoeTheme theme;
    float ui_scale;
    int start_minimized;
    int minimize_to_tray;
    int close_to_tray;
    int always_on_top;
    int confirm_clear_history;
} PoeAppConfig;

void poe_config_defaults(PoeAppConfig *config);
int poe_config_is_valid(const PoeAppConfig *config);

#endif
