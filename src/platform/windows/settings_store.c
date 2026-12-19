#include "platform/windows/settings_store.h"

#include <windows.h>
#include <wchar.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdio.h>

#define POE_HISTORY_MAGIC 0x31483250u
#define POE_HISTORY_VERSION 1u
#define POE_HISTORY_MAX_ENTRIES 32u

static int poe_settings_copy(wchar_t *destination, size_t capacity, const wchar_t *source)
{
    size_t length;
    if (destination == NULL || source == NULL || capacity == 0) return 0;
    length = wcslen(source);
    if (length >= capacity) return 0;
    memcpy(destination, source, (length + 1) * sizeof(wchar_t));
    return 1;
}

static int poe_settings_append(wchar_t *buffer, size_t capacity, const wchar_t *suffix)
{
    size_t length = wcslen(buffer);
    size_t suffix_length = wcslen(suffix);
    if (length + suffix_length >= capacity) return 0;
    memcpy(buffer + length, suffix, (suffix_length + 1) * sizeof(wchar_t));
    return 1;
}

static int poe_settings_path(wchar_t *directory, size_t directory_capacity,
    wchar_t *file_path, size_t file_capacity, int create_directory)
{
    DWORD length;
    if (directory == NULL || file_path == NULL ||
        directory_capacity == 0 || file_capacity == 0) return 0;

    length = GetEnvironmentVariableW(L"APPDATA", directory, (DWORD)directory_capacity);
    if (length == 0 || length >= directory_capacity) return 0;
    if (!poe_settings_append(directory, directory_capacity, L"\\Firefog")) return 0;
    if (create_directory && !CreateDirectoryW(directory, NULL) &&
        GetLastError() != ERROR_ALREADY_EXISTS) return 0;
    if (!poe_settings_append(directory, directory_capacity, L"\\Poe2PriceChecker")) return 0;
    if (create_directory && !CreateDirectoryW(directory, NULL) &&
        GetLastError() != ERROR_ALREADY_EXISTS) return 0;
    if (wcslen(directory) >= file_capacity) return 0;
    if (!poe_settings_copy(file_path, file_capacity, directory)) return 0;
    if (!poe_settings_append(file_path, file_capacity, L"\\settings.ini")) return 0;
    return 1;
}

static int poe_history_path(wchar_t *directory, size_t directory_capacity,
    wchar_t *file_path, size_t file_capacity, int create_directory)
{
    if (!poe_settings_path(directory, directory_capacity, file_path, file_capacity, create_directory))
        return 0;
    if (!poe_settings_copy(file_path, file_capacity, directory)) return 0;
    return poe_settings_append(file_path, file_capacity, L"\\history.bin");
}

int poe_settings_load(PoeAppConfig *config)
{
    wchar_t directory[MAX_PATH * 4];
    wchar_t file_path[MAX_PATH * 4];
    wchar_t scale_text[32];
    wchar_t league_id[POE_CONFIG_LEAGUE_ID_CAPACITY];
    DWORD attributes;
    PoeAppConfig loaded;

    if (config == NULL) return 0;
    poe_config_defaults(&loaded);
    if (!poe_settings_path(directory, sizeof(directory) / sizeof(directory[0]),
            file_path, sizeof(file_path) / sizeof(file_path[0]), 0)) return 0;
    attributes = GetFileAttributesW(file_path);
    if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
        return 0;

    loaded.backend = (PoeRendererBackend)GetPrivateProfileIntW(L"Application", L"Renderer", loaded.backend, file_path);
    loaded.language = (PoeLanguage)GetPrivateProfileIntW(L"Application", L"Language", loaded.language, file_path);
    loaded.theme = (PoeTheme)GetPrivateProfileIntW(L"Appearance", L"Theme", loaded.theme, file_path);
    (void)GetPrivateProfileStringW(L"Market", L"LeagueId", L"Standard", league_id,
        (DWORD)(sizeof(league_id) / sizeof(league_id[0])), file_path);
    if (WideCharToMultiByte(CP_UTF8, 0, league_id, -1, loaded.selected_league_id,
            (int)sizeof(loaded.selected_league_id), NULL, NULL) == 0) return 0;
    (void)GetPrivateProfileStringW(L"Appearance", L"Scale", L"1.0", scale_text,
        (DWORD)(sizeof(scale_text) / sizeof(scale_text[0])), file_path);
    loaded.ui_scale = (float)wcstod(scale_text, NULL);
    loaded.start_minimized = GetPrivateProfileIntW(L"Window", L"StartMinimized", loaded.start_minimized, file_path) != 0;
    loaded.minimize_to_tray = GetPrivateProfileIntW(L"Window", L"MinimizeToTray", loaded.minimize_to_tray, file_path) != 0;
    loaded.close_to_tray = GetPrivateProfileIntW(L"Window", L"CloseToTray", loaded.close_to_tray, file_path) != 0;
    loaded.always_on_top = GetPrivateProfileIntW(L"Window", L"AlwaysOnTop", loaded.always_on_top, file_path) != 0;
    loaded.confirm_clear_history = GetPrivateProfileIntW(L"Behavior", L"ConfirmClearHistory", loaded.confirm_clear_history, file_path) != 0;
    {
        static const wchar_t *enabled_keys[POE_HOTKEY_ACTION_COUNT] = {
            L"ToggleWindowEnabled", L"OpenSettingsEnabled", L"ToggleOverlayEnabled"
        };
        static const wchar_t *key_keys[POE_HOTKEY_ACTION_COUNT] = {
            L"ToggleWindowKey", L"OpenSettingsKey", L"ToggleOverlayKey"
        };
        static const wchar_t *modifier_keys[POE_HOTKEY_ACTION_COUNT] = {
            L"ToggleWindowModifiers", L"OpenSettingsModifiers", L"ToggleOverlayModifiers"
        };
        unsigned int index;
        for (index = 0; index < POE_HOTKEY_ACTION_COUNT; ++index) {
            loaded.hotkeys[index].enabled = GetPrivateProfileIntW(L"Hotkeys", enabled_keys[index],
                loaded.hotkeys[index].enabled, file_path) != 0;
            loaded.hotkeys[index].virtual_key = (unsigned int)GetPrivateProfileIntW(L"Hotkeys",
                key_keys[index], (int)loaded.hotkeys[index].virtual_key, file_path);
            loaded.hotkeys[index].modifiers = (unsigned int)GetPrivateProfileIntW(L"Hotkeys",
                modifier_keys[index], (int)loaded.hotkeys[index].modifiers, file_path);
        }
    }

    {
        loaded.overlay_enabled = GetPrivateProfileIntW(L"Overlay", L"Enabled", loaded.overlay_enabled, file_path) != 0;
        loaded.overlay_x = GetPrivateProfileIntW(L"Overlay", L"X", loaded.overlay_x, file_path);
        loaded.overlay_y = GetPrivateProfileIntW(L"Overlay", L"Y", loaded.overlay_y, file_path);
        loaded.overlay_opacity = (float)GetPrivateProfileIntW(L"Overlay", L"OpacityPercent",
            (int)(loaded.overlay_opacity * 100.0f), file_path) / 100.0f;
        loaded.overlay_click_through = GetPrivateProfileIntW(L"Overlay", L"ClickThrough", loaded.overlay_click_through, file_path) != 0;
        loaded.overlay_show_item_info = GetPrivateProfileIntW(L"Overlay", L"ShowItemInfo", loaded.overlay_show_item_info, file_path) != 0;
        loaded.overlay_show_price_check = GetPrivateProfileIntW(L"Overlay", L"ShowPriceCheck", loaded.overlay_show_price_check, file_path) != 0;
        loaded.overlay_show_status = GetPrivateProfileIntW(L"Overlay", L"ShowStatus", loaded.overlay_show_status, file_path) != 0;
    }

    if (!poe_config_is_valid(&loaded)) return 0;
    *config = loaded;
    return 1;
}

int poe_settings_save(const PoeAppConfig *config)
{
    wchar_t directory[MAX_PATH * 4];
    wchar_t file_path[MAX_PATH * 4];
    wchar_t value[32];
    size_t value_capacity = sizeof(value) / sizeof(value[0]);

    if (!poe_config_is_valid(config) ||
        !poe_settings_path(directory, sizeof(directory) / sizeof(directory[0]),
            file_path, sizeof(file_path) / sizeof(file_path[0]), 1)) return 0;

    (void)swprintf(value, value_capacity, L"%d", (int)config->backend);
    if (!WritePrivateProfileStringW(L"Application", L"Renderer", value, file_path)) return 0;
    (void)swprintf(value, value_capacity, L"%d", (int)config->language);
    if (!WritePrivateProfileStringW(L"Application", L"Language", value, file_path)) return 0;
    (void)swprintf(value, value_capacity, L"%d", (int)config->theme);
    if (!WritePrivateProfileStringW(L"Appearance", L"Theme", value, file_path)) return 0;
    {
        wchar_t league_id[POE_CONFIG_LEAGUE_ID_CAPACITY];
        if (MultiByteToWideChar(CP_UTF8, 0, config->selected_league_id, -1,
                league_id, (int)(sizeof(league_id) / sizeof(league_id[0]))) == 0) return 0;
        if (!WritePrivateProfileStringW(L"Market", L"LeagueId", league_id, file_path)) return 0;
    }
    (void)swprintf(value, value_capacity, L"%.2f", (double)config->ui_scale);
    if (!WritePrivateProfileStringW(L"Appearance", L"Scale", value, file_path)) return 0;

    (void)swprintf(value, value_capacity, L"%d", config->start_minimized);
    if (!WritePrivateProfileStringW(L"Window", L"StartMinimized", value, file_path)) return 0;
    (void)swprintf(value, value_capacity, L"%d", config->minimize_to_tray);
    if (!WritePrivateProfileStringW(L"Window", L"MinimizeToTray", value, file_path)) return 0;
    (void)swprintf(value, value_capacity, L"%d", config->close_to_tray);
    if (!WritePrivateProfileStringW(L"Window", L"CloseToTray", value, file_path)) return 0;
    (void)swprintf(value, value_capacity, L"%d", config->always_on_top);
    if (!WritePrivateProfileStringW(L"Window", L"AlwaysOnTop", value, file_path)) return 0;
    (void)swprintf(value, value_capacity, L"%d", config->confirm_clear_history);
    if (!WritePrivateProfileStringW(L"Behavior", L"ConfirmClearHistory", value, file_path)) return 0;
    {
        static const wchar_t *enabled_keys[POE_HOTKEY_ACTION_COUNT] = {
            L"ToggleWindowEnabled", L"OpenSettingsEnabled", L"ToggleOverlayEnabled"
        };
        static const wchar_t *key_keys[POE_HOTKEY_ACTION_COUNT] = {
            L"ToggleWindowKey", L"OpenSettingsKey", L"ToggleOverlayKey"
        };
        static const wchar_t *modifier_keys[POE_HOTKEY_ACTION_COUNT] = {
            L"ToggleWindowModifiers", L"OpenSettingsModifiers", L"ToggleOverlayModifiers"
        };
        unsigned int index;
        for (index = 0; index < POE_HOTKEY_ACTION_COUNT; ++index) {
            (void)swprintf(value, value_capacity, L"%d", config->hotkeys[index].enabled);
            if (!WritePrivateProfileStringW(L"Hotkeys", enabled_keys[index], value, file_path)) return 0;
            (void)swprintf(value, value_capacity, L"%u", config->hotkeys[index].virtual_key);
            if (!WritePrivateProfileStringW(L"Hotkeys", key_keys[index], value, file_path)) return 0;
            (void)swprintf(value, value_capacity, L"%u", config->hotkeys[index].modifiers);
            if (!WritePrivateProfileStringW(L"Hotkeys", modifier_keys[index], value, file_path)) return 0;
        }
    }
    (void)swprintf(value, value_capacity, L"%d", config->overlay_enabled);
    if (!WritePrivateProfileStringW(L"Overlay", L"Enabled", value, file_path)) return 0;
    (void)swprintf(value, value_capacity, L"%d", config->overlay_x);
    if (!WritePrivateProfileStringW(L"Overlay", L"X", value, file_path)) return 0;
    (void)swprintf(value, value_capacity, L"%d", config->overlay_y);
    if (!WritePrivateProfileStringW(L"Overlay", L"Y", value, file_path)) return 0;
    (void)swprintf(value, value_capacity, L"%d", (int)(config->overlay_opacity * 100.0f + 0.5f));
    if (!WritePrivateProfileStringW(L"Overlay", L"OpacityPercent", value, file_path)) return 0;
    (void)swprintf(value, value_capacity, L"%d", config->overlay_click_through);
    if (!WritePrivateProfileStringW(L"Overlay", L"ClickThrough", value, file_path)) return 0;
    (void)swprintf(value, value_capacity, L"%d", config->overlay_show_item_info);
    if (!WritePrivateProfileStringW(L"Overlay", L"ShowItemInfo", value, file_path)) return 0;
    (void)swprintf(value, value_capacity, L"%d", config->overlay_show_price_check);
    if (!WritePrivateProfileStringW(L"Overlay", L"ShowPriceCheck", value, file_path)) return 0;
    (void)swprintf(value, value_capacity, L"%d", config->overlay_show_status);
    if (!WritePrivateProfileStringW(L"Overlay", L"ShowStatus", value, file_path)) return 0;
    return 1;
}

int poe_history_load(PoeHistoryLoadItemCallback callback, void *user_data, size_t *loaded_count)
{
    wchar_t directory[MAX_PATH * 4];
    wchar_t file_path[MAX_PATH * 4];
    HANDLE file;
    DWORD header[3];
    DWORD bytes_read;
    DWORD index;
    char item_text[POE_ITEM_TEXT_CAPACITY];

    if (loaded_count != NULL) *loaded_count = 0;
    if (callback == NULL ||
        !poe_history_path(directory, sizeof(directory) / sizeof(directory[0]),
            file_path, sizeof(file_path) / sizeof(file_path[0]), 0)) return 0;

    file = CreateFileW(file_path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return 0;

    if (!ReadFile(file, header, sizeof(header), &bytes_read, NULL) ||
        bytes_read != sizeof(header) || header[0] != POE_HISTORY_MAGIC ||
        header[1] != POE_HISTORY_VERSION || header[2] > POE_HISTORY_MAX_ENTRIES) {
        CloseHandle(file);
        return 0;
    }

    for (index = 0; index < header[2]; ++index) {
        DWORD text_length;
        if (!ReadFile(file, &text_length, sizeof(text_length), &bytes_read, NULL) ||
            bytes_read != sizeof(text_length) || text_length == 0 ||
            text_length >= sizeof(item_text)) {
            CloseHandle(file);
            return 0;
        }
        if (!ReadFile(file, item_text, text_length, &bytes_read, NULL) ||
            bytes_read != text_length) {
            CloseHandle(file);
            return 0;
        }
        item_text[text_length] = '\0';
        if (callback(user_data, item_text) && loaded_count != NULL) ++*loaded_count;
    }

    CloseHandle(file);
    return 1;
}

int poe_history_save(size_t item_count, PoeHistoryGetItemCallback get_item, void *user_data)
{
    wchar_t directory[MAX_PATH * 4];
    wchar_t file_path[MAX_PATH * 4];
    wchar_t temporary_path[MAX_PATH * 4];
    HANDLE file;
    DWORD header[3];
    DWORD bytes_written;
    size_t index;
    int succeeded = 0;

    if (item_count > POE_HISTORY_MAX_ENTRIES || get_item == NULL ||
        !poe_history_path(directory, sizeof(directory) / sizeof(directory[0]),
            file_path, sizeof(file_path) / sizeof(file_path[0]), 1)) return 0;
    if (!poe_settings_copy(temporary_path, sizeof(temporary_path) / sizeof(temporary_path[0]), file_path)) return 0;
    if (!poe_settings_append(temporary_path, sizeof(temporary_path) / sizeof(temporary_path[0]), L".tmp"))
        return 0;

    file = CreateFileW(temporary_path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return 0;

    header[0] = POE_HISTORY_MAGIC;
    header[1] = POE_HISTORY_VERSION;
    header[2] = (DWORD)item_count;
    if (!WriteFile(file, header, sizeof(header), &bytes_written, NULL) ||
        bytes_written != sizeof(header)) goto cleanup;

    for (index = 0; index < item_count; ++index) {
        const char *text = get_item(user_data, index);
        size_t text_length;
        DWORD length;
        if (text == NULL) goto cleanup;
        text_length = strlen(text);
        if (text_length == 0 || text_length >= POE_ITEM_TEXT_CAPACITY) goto cleanup;
        length = (DWORD)text_length;
        if (!WriteFile(file, &length, sizeof(length), &bytes_written, NULL) ||
            bytes_written != sizeof(length)) goto cleanup;
        if (!WriteFile(file, text, length, &bytes_written, NULL) || bytes_written != length)
            goto cleanup;
    }

    if (!FlushFileBuffers(file)) goto cleanup;
    succeeded = 1;

cleanup:
    CloseHandle(file);
    if (succeeded) {
        if (!MoveFileExW(temporary_path, file_path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
            DeleteFileW(temporary_path);
            return 0;
        }
        return 1;
    }
    DeleteFileW(temporary_path);
    return 0;
}

