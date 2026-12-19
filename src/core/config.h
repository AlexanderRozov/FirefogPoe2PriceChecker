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

#define POE_HOTKEY_ACTION_COUNT 3
#define POE_CONFIG_LEAGUE_ID_CAPACITY 96

typedef enum PoeHotkeyAction {
    POE_HOTKEY_TOGGLE_WINDOW = 0,
    POE_HOTKEY_OPEN_SETTINGS = 1,
    POE_HOTKEY_TOGGLE_OVERLAY = 2
} PoeHotkeyAction;

enum {
    POE_HOTKEY_MOD_ALT = 1u << 0,
    POE_HOTKEY_MOD_CONTROL = 1u << 1,
    POE_HOTKEY_MOD_SHIFT = 1u << 2,
    POE_HOTKEY_MOD_WINDOWS = 1u << 3
};

typedef struct PoeHotkey {
    unsigned int virtual_key;
    unsigned int modifiers;
    int enabled;
} PoeHotkey;

typedef struct PoeAppConfig {
    PoeRendererBackend backend;
    PoeLanguage language;
    PoeTheme theme;
    char selected_league_id[POE_CONFIG_LEAGUE_ID_CAPACITY];
    float ui_scale;
    int start_minimized;
    int minimize_to_tray;
    int close_to_tray;
    int always_on_top;
    int confirm_clear_history;
    PoeHotkey hotkeys[POE_HOTKEY_ACTION_COUNT];
    int overlay_enabled;
    int overlay_x;
    int overlay_y;
    float overlay_opacity;
    int overlay_click_through;
    int overlay_show_item_info;
    int overlay_show_price_check;
    int overlay_show_status;
} PoeAppConfig;

void poe_config_defaults(PoeAppConfig *config);
int poe_config_is_valid(const PoeAppConfig *config);
int poe_config_hotkeys_have_conflicts(const PoeHotkey hotkeys[POE_HOTKEY_ACTION_COUNT]);

#endif
