#include "platform/windows/settings_store.h"

#include <windows.h>
#include <wchar.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdio.h>

#define POE_HISTORY_MAGIC 0x31483250u
#define POE_HISTORY_VERSION 1u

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
    wcscpy(file_path, directory);
    if (!poe_settings_append(file_path, file_capacity, L"\\settings.ini")) return 0;
    return 1;
}

static int poe_history_path(wchar_t *directory, size_t directory_capacity,
    wchar_t *file_path, size_t file_capacity, int create_directory)
{
    if (!poe_settings_path(directory, directory_capacity, file_path, file_capacity, create_directory))
        return 0;
    wcscpy(file_path, directory);
    return poe_settings_append(file_path, file_capacity, L"\\history.bin");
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
    if (!poe_settings_path(directory, sizeof(directory) / sizeof(directory[0]),
            file_path, sizeof(file_path) / sizeof(file_path[0]), 0)) return 0;
    attributes = GetFileAttributesW(file_path);
    if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
        return 0;

    loaded.backend = (PoeRendererBackend)GetPrivateProfileIntW(L"Application", L"Renderer", loaded.backend, file_path);
    loaded.language = (PoeLanguage)GetPrivateProfileIntW(L"Application", L"Language", loaded.language, file_path);
    loaded.theme = (PoeTheme)GetPrivateProfileIntW(L"Appearance", L"Theme", loaded.theme, file_path);
    (void)GetPrivateProfileStringW(L"Appearance", L"Scale", L"1.0", scale_text,
        (DWORD)(sizeof(scale_text) / sizeof(scale_text[0])), file_path);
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
    (void)swprintf(value, value_capacity, L"%.2f", (double)config->ui_scale);
    return WritePrivateProfileStringW(L"Appearance", L"Scale", value, file_path) != 0;
}

int poe_history_load(PoeApplicationState *application)
{
    wchar_t directory[MAX_PATH * 4];
    wchar_t file_path[MAX_PATH * 4];
    HANDLE file;
    DWORD header[3];
    DWORD bytes_read;
    DWORD index;
    char item_text[POE_ITEM_TEXT_CAPACITY];
    PoeApplicationIntent intent;

    if (application == NULL ||
        !poe_history_path(directory, sizeof(directory) / sizeof(directory[0]),
            file_path, sizeof(file_path) / sizeof(file_path[0]), 0)) return 0;

    file = CreateFileW(file_path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return 0;

    if (!ReadFile(file, header, sizeof(header), &bytes_read, NULL) ||
        bytes_read != sizeof(header) || header[0] != POE_HISTORY_MAGIC ||
        header[1] != POE_HISTORY_VERSION || header[2] > POE_RECENT_CHECK_CAPACITY) {
        CloseHandle(file);
        return 0;
    }

    memset(&intent, 0, sizeof(intent));
    intent.type = POE_INTENT_CHECK_ITEM;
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
        intent.data.item_text = item_text;
        (void)poe_application_dispatch(application, &intent);
    }

    CloseHandle(file);
    if (application->recent_count > 0) {
        (void)snprintf(application->status, sizeof(application->status),
            "Loaded %u saved item checks.", (unsigned)application->recent_count);
    }
    return 1;
}

int poe_history_save(const PoeApplicationState *application)
{
    wchar_t directory[MAX_PATH * 4];
    wchar_t file_path[MAX_PATH * 4];
    wchar_t temporary_path[MAX_PATH * 4];
    HANDLE file;
    DWORD header[3];
    DWORD bytes_written;
    size_t index;
    int succeeded = 0;

    if (application == NULL ||
        !poe_history_path(directory, sizeof(directory) / sizeof(directory[0]),
            file_path, sizeof(file_path) / sizeof(file_path[0]), 1)) return 0;
    wcscpy(temporary_path, file_path);
    if (!poe_settings_append(temporary_path, sizeof(temporary_path) / sizeof(temporary_path[0]), L".tmp"))
        return 0;

    file = CreateFileW(temporary_path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return 0;

    header[0] = POE_HISTORY_MAGIC;
    header[1] = POE_HISTORY_VERSION;
    header[2] = (DWORD)application->recent_count;
    if (!WriteFile(file, header, sizeof(header), &bytes_written, NULL) ||
        bytes_written != sizeof(header)) goto cleanup;

    for (index = 0; index < application->recent_count; ++index) {
        const char *text = application->recent[index].item.raw_text;
        size_t text_length = strlen(text);
        DWORD length;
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
