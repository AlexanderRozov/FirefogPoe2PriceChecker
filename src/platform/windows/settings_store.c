#include "platform/windows/settings_store.h"

#include <windows.h>
#include <wchar.h>
#include <stdlib.h>

static int poe_settings_path(wchar_t *directory, size_t directory_capacity,
    wchar_t *file_path, size_t file_capacity, int create_directory)
{
    DWORD length;
    wchar_t *separator;
    if (directory == NULL || file_path == NULL ||
        directory_capacity == 0 || file_capacity == 0) return 0;

    length = GetEnvironmentVariableW(L"APPDATA", directory, (DWORD)directory_capacity);
    if (length == 0 || length >= directory_capacity) return 0;

    if (wcscat_s(directory, directory_capacity, L"\\Firefog") != 0) return 0;
    if (create_directory && !CreateDirectoryW(directory, NULL) &&
        GetLastError() != ERROR_ALREADY_EXISTS) return 0;

    if (wcscat_s(directory, directory_capacity, L"\\Poe2PriceChecker") != 0) return 0;
    if (create_directory && !CreateDirectoryW(directory, NULL) &&
        GetLastError() != ERROR_ALREADY_EXISTS) return 0;

    if (wcscpy_s(file_path, file_capacity, directory) != 0 ||
        wcscat_s(file_path, file_capacity, L"\\settings.ini") != 0) return 0;

    separator = wcsrchr(file_path, L'\\');
    return separator != NULL;
}

int poe_settings_load(PoeAppConfig *config)
{
    wchar_t directory[MAX_PATH * 4];
    wchar_t file_path[MAX_PATH * 4];
    wchar_t scale_text[32];
    DWORD attributes;
    PoeAppConfig loaded;

    if (config == NULL) return 0;
    poe_config_defaults(&loaded);
    if (!poe_settings_path(directory, _countof(directory), file_path, _countof(file_path), 0))
        return 0;

    attributes = GetFileAttributesW(file_path);
    if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
        return 0;

    loaded.backend = (PoeRendererBackend)GetPrivateProfileIntW(L"Application", L"Renderer", loaded.backend, file_path);
    loaded.language = (PoeLanguage)GetPrivateProfileIntW(L"Application", L"Language", loaded.language, file_path);
    loaded.theme = (PoeTheme)GetPrivateProfileIntW(L"Appearance", L"Theme", loaded.theme, file_path);
    (void)GetPrivateProfileStringW(L"Appearance", L"Scale", L"1.0", scale_text,
        (DWORD)_countof(scale_text), file_path);
    loaded.ui_scale = (float)wcstod(scale_text, NULL);

    if (!poe_config_is_valid(&loaded)) return 0;
    *config = loaded;
    return 1;
}

int poe_settings_save(const PoeAppConfig *config)
{
    wchar_t directory[MAX_PATH * 4];
    wchar_t file_path[MAX_PATH * 4];
    wchar_t value[32];
    if (!poe_config_is_valid(config) ||
        !poe_settings_path(directory, _countof(directory), file_path, _countof(file_path), 1))
        return 0;

    _snwprintf_s(value, _countof(value), _TRUNCATE, L"%d", (int)config->backend);
    if (!WritePrivateProfileStringW(L"Application", L"Renderer", value, file_path)) return 0;
    _snwprintf_s(value, _countof(value), _TRUNCATE, L"%d", (int)config->language);
    if (!WritePrivateProfileStringW(L"Application", L"Language", value, file_path)) return 0;
    _snwprintf_s(value, _countof(value), _TRUNCATE, L"%d", (int)config->theme);
    if (!WritePrivateProfileStringW(L"Appearance", L"Theme", value, file_path)) return 0;
    _snwprintf_s(value, _countof(value), _TRUNCATE, L"%.2f", (double)config->ui_scale);
    return WritePrivateProfileStringW(L"Appearance", L"Scale", value, file_path) != 0;
}
