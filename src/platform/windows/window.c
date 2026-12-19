#include "platform/windows/window.h"

#include <string.h>
#include <wchar.h>
#include <nuklear.h>
#include <shellapi.h>

static void poe_window_clipboard_copy(nk_handle user_data, const char *text, int length)
{
    int wide_length;
    HGLOBAL clipboard_memory;
    wchar_t *wide_text;
    (void)user_data;
    if (text == NULL || length <= 0) return;

    wide_length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, length, NULL, 0);
    if (wide_length <= 0) return;
    clipboard_memory = GlobalAlloc(GMEM_MOVEABLE, ((SIZE_T)wide_length + 1) * sizeof(wchar_t));
    if (clipboard_memory == NULL) return;
    wide_text = (wchar_t *)GlobalLock(clipboard_memory);
    if (wide_text == NULL) { GlobalFree(clipboard_memory); return; }
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, length, wide_text, wide_length) != wide_length) {
        GlobalUnlock(clipboard_memory);
        GlobalFree(clipboard_memory);
        return;
    }
    wide_text[wide_length] = L'\0';
    GlobalUnlock(clipboard_memory);
    if (!OpenClipboard(NULL)) { GlobalFree(clipboard_memory); return; }
    EmptyClipboard();
    if (SetClipboardData(CF_UNICODETEXT, clipboard_memory) == NULL) GlobalFree(clipboard_memory);
    CloseClipboard();
}

static void poe_window_clipboard_paste(nk_handle user_data, struct nk_text_edit *edit)
{
    HANDLE data;
    const wchar_t *wide_text;
    char *utf8_text;
    int wide_length;
    int utf8_length;
    (void)user_data;
    if (edit == NULL || !OpenClipboard(NULL)) return;
    data = GetClipboardData(CF_UNICODETEXT);
    if (data == NULL) { CloseClipboard(); return; }
    wide_text = (const wchar_t *)GlobalLock(data);
    if (wide_text == NULL) { CloseClipboard(); return; }
    wide_length = (int)wcslen(wide_text);
    utf8_length = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide_text, wide_length, NULL, 0, NULL, NULL);
    if (utf8_length > 0) {
        utf8_text = (char *)HeapAlloc(GetProcessHeap(), 0, (SIZE_T)utf8_length);
        if (utf8_text != NULL) {
            if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide_text, wide_length,
                    utf8_text, utf8_length, NULL, NULL) == utf8_length)
                (void)nk_textedit_paste(edit, utf8_text, utf8_length);
            HeapFree(GetProcessHeap(), 0, utf8_text);
        }
    }
    GlobalUnlock(data);
    CloseClipboard();
}

int poe_window_read_clipboard_utf8(void *user_data, char *destination, size_t capacity)
{
    HANDLE data;
    const wchar_t *wide_text;
    int wide_length;
    int utf8_length;
    int converted_length;
    int succeeded = 0;
    (void)user_data;
    if (destination == NULL || capacity == 0 || !OpenClipboard(NULL)) return 0;
    destination[0] = '\0';
    data = GetClipboardData(CF_UNICODETEXT);
    if (data == NULL) { CloseClipboard(); return 0; }
    wide_text = (const wchar_t *)GlobalLock(data);
    if (wide_text == NULL) { CloseClipboard(); return 0; }
    wide_length = (int)wcslen(wide_text);
    utf8_length = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide_text, wide_length, NULL, 0, NULL, NULL);
    if (utf8_length > 0 && (size_t)utf8_length < capacity) {
        converted_length = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide_text, wide_length,
            destination, utf8_length, NULL, NULL);
        if (converted_length == utf8_length) { destination[utf8_length] = '\0'; succeeded = 1; }
        else destination[0] = '\0';
    }
    GlobalUnlock(data);
    CloseClipboard();
    return succeeded;
}

void poe_window_configure_clipboard(struct nk_context *context)
{
    if (context == NULL) return;
    context->clip.userdata = nk_handle_ptr(NULL);
    context->clip.copy = poe_window_clipboard_copy;
    context->clip.paste = poe_window_clipboard_paste;
}

#define POE_WINDOW_CLASS_NAME L"FirefogPoe2PriceCheckerWindow"
#define POE_TRAY_ICON_ID 1
#define POE_TRAY_MENU_OPEN 1001
#define POE_TRAY_MENU_SETTINGS 1002
#define POE_TRAY_MENU_EXIT 1003
#define POE_TRAY_MENU_CONFIG_FOLDER 1004

static int poe_window_add_tray_icon(PoeWindow *window)
{
    NOTIFYICONDATAW icon_data;
    if (window == NULL || window->hwnd == NULL) return 0;
    memset(&icon_data, 0, sizeof(icon_data));
    icon_data.cbSize = sizeof(icon_data);
    icon_data.hWnd = window->hwnd;
    icon_data.uID = POE_TRAY_ICON_ID;
    icon_data.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    icon_data.uCallbackMessage = POE_WINDOW_MESSAGE_TRAY;
    icon_data.hIcon = LoadIconW(NULL, IDI_APPLICATION);
    (void)wcsncpy(icon_data.szTip, L"Firefog PoE2 Price Checker",
        sizeof(icon_data.szTip) / sizeof(icon_data.szTip[0]) - 1);
    icon_data.szTip[(sizeof(icon_data.szTip) / sizeof(icon_data.szTip[0])) - 1] = L'\0';
    if (!Shell_NotifyIconW(NIM_ADD, &icon_data)) return 0;
    window->tray_added = 1;
    return 1;
}

static void poe_window_remove_tray_icon(PoeWindow *window)
{
    NOTIFYICONDATAW icon_data;
    if (window == NULL || !window->tray_added || window->hwnd == NULL) return;
    memset(&icon_data, 0, sizeof(icon_data));
    icon_data.cbSize = sizeof(icon_data);
    icon_data.hWnd = window->hwnd;
    icon_data.uID = POE_TRAY_ICON_ID;
    (void)Shell_NotifyIconW(NIM_DELETE, &icon_data);
    window->tray_added = 0;
}

static void poe_window_open_config_folder(PoeWindow *window)
{
    wchar_t path[MAX_PATH * 4];
    DWORD length;
    const wchar_t suffix[] = L"\\Firefog\\Poe2PriceChecker";
    size_t capacity = sizeof(path) / sizeof(path[0]);
    size_t suffix_length = sizeof(suffix) / sizeof(suffix[0]) - 1;

    if (window == NULL || window->hwnd == NULL) return;
    length = GetEnvironmentVariableW(L"APPDATA", path, (DWORD)capacity);
    if (length == 0 || length >= capacity || (size_t)length + suffix_length >= capacity) return;
    memcpy(path + length, suffix, (suffix_length + 1) * sizeof(wchar_t));
    (void)ShellExecuteW(window->hwnd, L"open", path, NULL, NULL, SW_SHOWNORMAL);
}

static void poe_window_show_tray_menu(PoeWindow *window)
{
    HMENU menu;
    POINT cursor;
    if (window == NULL || window->hwnd == NULL) return;
    menu = CreatePopupMenu();
    if (menu == NULL) return;
    (void)AppendMenuW(menu, MF_STRING, POE_TRAY_MENU_OPEN, L"Open");
    (void)AppendMenuW(menu, MF_STRING, POE_TRAY_MENU_SETTINGS, L"Settings");
    (void)AppendMenuW(menu, MF_STRING, POE_TRAY_MENU_CONFIG_FOLDER, L"Open config folder");
    (void)AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    (void)AppendMenuW(menu, MF_STRING, POE_TRAY_MENU_EXIT, L"Exit");
    GetCursorPos(&cursor);
    SetForegroundWindow(window->hwnd);
    (void)TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN | TPM_LEFTALIGN,
        cursor.x, cursor.y, 0, window->hwnd, NULL);
    (void)PostMessageW(window->hwnd, WM_NULL, 0, 0);
    DestroyMenu(menu);
}

static LRESULT CALLBACK poe_window_proc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
{
    PoeWindow *window = (PoeWindow *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    if (message == WM_NCCREATE) {
        const CREATESTRUCTW *create_info = (const CREATESTRUCTW *)lparam;
        window = (PoeWindow *)create_info->lpCreateParams;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)window);
    }
    if (window == NULL) return DefWindowProcW(hwnd, message, wparam, lparam);

    switch (message) {
    case POE_WINDOW_MESSAGE_TRAY:
        if (lparam == WM_LBUTTONUP || lparam == WM_LBUTTONDBLCLK) {
            poe_window_show(window);
            return 0;
        }
        if (lparam == WM_RBUTTONUP || lparam == WM_CONTEXTMENU) {
            poe_window_show_tray_menu(window);
            return 0;
        }
        break;
    case WM_HOTKEY:
        if (wparam == POE_WINDOW_HOTKEY_ID_BASE + POE_HOTKEY_TOGGLE_WINDOW) {
            if (IsWindowVisible(hwnd)) poe_window_hide(window);
            else poe_window_show(window);
            return 0;
        }
        if (wparam == POE_WINDOW_HOTKEY_ID_BASE + POE_HOTKEY_OPEN_SETTINGS) {
            poe_window_show(window);
            PostMessageW(hwnd, POE_WINDOW_MESSAGE_OPEN_SETTINGS, 0, 0);
            return 0;
        }
        if (wparam == POE_WINDOW_HOTKEY_ID_BASE + POE_HOTKEY_TOGGLE_OVERLAY) {
            if (window->overlay_toggle_requests < 32u) ++window->overlay_toggle_requests;
            return 0;
        }
        break;
    case WM_COMMAND:
        switch (LOWORD(wparam)) {
        case POE_TRAY_MENU_OPEN:
            poe_window_show(window);
            return 0;
        case POE_TRAY_MENU_SETTINGS:
            poe_window_show(window);
            PostMessageW(hwnd, POE_WINDOW_MESSAGE_OPEN_SETTINGS, 0, 0);
            return 0;
        case POE_TRAY_MENU_CONFIG_FOLDER:
            poe_window_open_config_folder(window);
            return 0;
        case POE_TRAY_MENU_EXIT:
            window->closing = 1;
            DestroyWindow(hwnd);
            return 0;
        default:
            break;
        }
        break;
    case WM_SIZE:
        if (wparam == SIZE_MINIMIZED && window->minimize_to_tray) {
            ShowWindow(hwnd, SW_HIDE);
            return 0;
        }
        break;
    case WM_GETMINMAXINFO: {
        MINMAXINFO *size_info = (MINMAXINFO *)lparam;
        UINT dpi = window->dpi != 0 ? window->dpi : 96;
        size_info->ptMinTrackSize.x = MulDiv(720, (int)dpi, 96);
        size_info->ptMinTrackSize.y = MulDiv(560, (int)dpi, 96);
        return 0;
    }
    case WM_DPICHANGED: {
        const RECT *suggested = (const RECT *)lparam;
        window->dpi = HIWORD(wparam);
        SetWindowPos(hwnd, NULL, suggested->left, suggested->top,
            suggested->right - suggested->left, suggested->bottom - suggested->top,
            SWP_NOZORDER | SWP_NOACTIVATE);
        break;
    }
    case WM_QUERYENDSESSION:
        return TRUE;
    case WM_ENDSESSION:
        if (wparam != 0) {
            window->closing = 1;
            DestroyWindow(hwnd);
        }
        return 0;
    case WM_CLOSE:
        if (window->close_to_tray) {
            ShowWindow(hwnd, SW_HIDE);
            return 0;
        }
        window->closing = 1;
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        {
            unsigned int index;
            for (index = 0; index < POE_HOTKEY_ACTION_COUNT; ++index)
                UnregisterHotKey(hwnd, POE_WINDOW_HOTKEY_ID_BASE + index);
        }
        poe_window_remove_tray_icon(window);
        window->hwnd = NULL;
        PostQuitMessage(0);
        return 0;
    case WM_NCDESTROY:
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        break;
    case WM_PAINT: {
        PAINTSTRUCT paint;
        HDC dc = BeginPaint(hwnd, &paint);
        EndPaint(hwnd, &paint);
        (void)dc;
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    default:
        break;
    }

    if (window->event_handler != NULL &&
        window->event_handler(window->event_handler_data, hwnd, message, wparam, lparam))
        return 0;
    return DefWindowProcW(hwnd, message, wparam, lparam);
}

int poe_window_create(PoeWindow *window, const wchar_t *title, const PoeAppConfig *config)
{
    WNDCLASSEXW window_class;
    HINSTANCE instance;
    RECT rect = { 0, 0, 1100, 720 };
    UINT dpi = 96;
    if (window == NULL || title == NULL || config == NULL || !poe_config_is_valid(config)) return 0;
    memset(window, 0, sizeof(*window));
    window->applied_settings = *config;
    window->has_applied_settings = 1;
    window->minimize_to_tray = config->minimize_to_tray;
    window->close_to_tray = config->close_to_tray;

    (void)SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    instance = GetModuleHandleW(NULL);
    dpi = GetDpiForSystem();
    (void)AdjustWindowRectExForDpi(&rect, WS_OVERLAPPEDWINDOW, FALSE, 0, dpi);
    window->dpi = dpi;

    memset(&window_class, 0, sizeof(window_class));
    window_class.cbSize = sizeof(window_class);
    window_class.lpfnWndProc = poe_window_proc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorW(NULL, IDC_ARROW);
    window_class.lpszClassName = POE_WINDOW_CLASS_NAME;
    if (!RegisterClassExW(&window_class) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return 0;

    window->hwnd = CreateWindowExW(0, POE_WINDOW_CLASS_NAME, title, WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left, rect.bottom - rect.top,
        NULL, NULL, instance, window);
    if (window->hwnd == NULL) return 0;
    window->dpi = GetDpiForWindow(window->hwnd);
    if (!poe_window_add_tray_icon(window)) {
        DestroyWindow(window->hwnd);
        window->hwnd = NULL;
        return 0;
    }
    poe_window_apply_settings(window, config);
    if (config->start_minimized) {
        ShowWindow(window->hwnd, SW_HIDE);
    } else {
        ShowWindow(window->hwnd, SW_SHOW);
        UpdateWindow(window->hwnd);
    }
    return 1;
}

void poe_window_events(PoeWindow *window)
{
    MSG message;
    if (window == NULL) return;
    while (PeekMessageW(&message, NULL, 0, 0, PM_REMOVE)) {
        if (message.message == WM_QUIT) { window->closing = 1; continue; }
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
}

void poe_window_destroy(PoeWindow *window)
{
    if (window == NULL) return;
    if (window->hwnd != NULL) {
        unsigned int index;
        for (index = 0; index < POE_HOTKEY_ACTION_COUNT; ++index)
            UnregisterHotKey(window->hwnd, POE_WINDOW_HOTKEY_ID_BASE + index);
        DestroyWindow(window->hwnd);
        window->hwnd = NULL;
    }
    window->event_handler = NULL;
    window->event_handler_data = NULL;
}

void poe_window_set_event_handler(PoeWindow *window, PoeWindowEventHandler handler, void *user_data)
{
    if (window == NULL) return;
    window->event_handler = handler;
    window->event_handler_data = user_data;
}

void poe_window_show(PoeWindow *window)
{
    if (window == NULL || window->hwnd == NULL) return;
    ShowWindow(window->hwnd, IsIconic(window->hwnd) ? SW_RESTORE : SW_SHOW);
    SetForegroundWindow(window->hwnd);
}

void poe_window_hide(PoeWindow *window)
{
    if (window != NULL && window->hwnd != NULL) ShowWindow(window->hwnd, SW_HIDE);
}

static UINT poe_window_hotkey_modifiers(unsigned int modifiers)
{
    UINT result = MOD_NOREPEAT;
    if ((modifiers & POE_HOTKEY_MOD_ALT) != 0) result |= MOD_ALT;
    if ((modifiers & POE_HOTKEY_MOD_CONTROL) != 0) result |= MOD_CONTROL;
    if ((modifiers & POE_HOTKEY_MOD_SHIFT) != 0) result |= MOD_SHIFT;
    if ((modifiers & POE_HOTKEY_MOD_WINDOWS) != 0) result |= MOD_WIN;
    return result;
}

void poe_window_apply_settings(PoeWindow *window, const PoeAppConfig *config)
{
    unsigned int index;
    if (window == NULL || window->hwnd == NULL || config == NULL) return;
    for (index = 0; index < POE_HOTKEY_ACTION_COUNT; ++index) {
        UnregisterHotKey(window->hwnd, POE_WINDOW_HOTKEY_ID_BASE + index);
    }
    window->hotkey_registration_errors = 0;
    if (!window->hotkey_capture_mode && poe_config_is_valid(config)) {
        for (index = 0; index < POE_HOTKEY_ACTION_COUNT; ++index) {
            const PoeHotkey *hotkey = &config->hotkeys[index];
            if (!hotkey->enabled) continue;
            if (!RegisterHotKey(window->hwnd, POE_WINDOW_HOTKEY_ID_BASE + index,
                    poe_window_hotkey_modifiers(hotkey->modifiers), hotkey->virtual_key))
                window->hotkey_registration_errors |= (1u << index);
        }
    } else {
        window->hotkey_registration_errors = (1u << POE_HOTKEY_ACTION_COUNT) - 1u;
    }
    window->minimize_to_tray = config->minimize_to_tray;
    window->close_to_tray = config->close_to_tray;
    window->always_on_top = config->always_on_top;
    SetWindowPos(window->hwnd,
        config->always_on_top ? HWND_TOPMOST : HWND_NOTOPMOST,
        0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

void poe_window_set_hotkey_capture_mode(PoeWindow *window, int active)
{
    unsigned int index;
    if (window == NULL || window->hwnd == NULL) return;
    active = active != 0;
    if (window->hotkey_capture_mode == active) return;
    window->hotkey_capture_mode = active;
    if (active) {
        for (index = 0; index < POE_HOTKEY_ACTION_COUNT; ++index)
            UnregisterHotKey(window->hwnd, POE_WINDOW_HOTKEY_ID_BASE + index);
        window->hotkey_registration_errors = 0;
    } else if (window->has_applied_settings) {
        PoeAppConfig settings = window->applied_settings;
        poe_window_apply_settings(window, &settings);
    }
}

int poe_window_hotkeys_have_errors(const PoeWindow *window)
{
    return window != NULL && window->hotkey_registration_errors != 0;
}

int poe_window_take_overlay_toggle_request(PoeWindow *window)
{
    unsigned int requested;
    if (window == NULL) return 0;
    requested = window->overlay_toggle_requests;
    window->overlay_toggle_requests = 0;
    return (int)requested;
}

float poe_window_get_scale(const PoeWindow *window)
{
    UINT dpi = window != NULL && window->hwnd != NULL ? GetDpiForWindow(window->hwnd) : 96;
    return (float)dpi / 96.0f;
}
