#include "platform/windows/window.h"

#include <string.h>
#include <wchar.h>

#include <nuklear.h>


static void poe_window_clipboard_copy(
    nk_handle user_data,
    const char *text,
    int length)
{
    int wide_length;
    HGLOBAL clipboard_memory;
    wchar_t *wide_text;

    (void)user_data;

    if (text == NULL || length <= 0) {
        return;
    }

    wide_length = MultiByteToWideChar(
        CP_UTF8,
        MB_ERR_INVALID_CHARS,
        text,
        length,
        NULL,
        0);
    if (wide_length <= 0) {
        return;
    }

    clipboard_memory = GlobalAlloc(
        GMEM_MOVEABLE,
        ((SIZE_T)wide_length + 1) * sizeof(wchar_t));
    if (clipboard_memory == NULL) {
        return;
    }

    wide_text = (wchar_t *)GlobalLock(clipboard_memory);
    if (wide_text == NULL) {
        GlobalFree(clipboard_memory);
        return;
    }

    if (MultiByteToWideChar(
            CP_UTF8,
            MB_ERR_INVALID_CHARS,
            text,
            length,
            wide_text,
            wide_length) != wide_length) {
        GlobalUnlock(clipboard_memory);
        GlobalFree(clipboard_memory);
        return;
    }

    wide_text[wide_length] = L'\0';
    GlobalUnlock(clipboard_memory);

    if (!OpenClipboard(NULL)) {
        GlobalFree(clipboard_memory);
        return;
    }

    EmptyClipboard();
    if (SetClipboardData(CF_UNICODETEXT, clipboard_memory) == NULL) {
        GlobalFree(clipboard_memory);
    }
    CloseClipboard();
}

static void poe_window_clipboard_paste(
    nk_handle user_data,
    struct nk_text_edit *edit)
{
    HANDLE clipboard_data;
    const wchar_t *wide_text;
    char *utf8_text;
    int wide_length;
    int utf8_length;

    (void)user_data;

    if (edit == NULL || !OpenClipboard(NULL)) {
        return;
    }

    clipboard_data = GetClipboardData(CF_UNICODETEXT);
    if (clipboard_data == NULL) {
        CloseClipboard();
        return;
    }

    wide_text = (const wchar_t *)GlobalLock(clipboard_data);
    if (wide_text == NULL) {
        CloseClipboard();
        return;
    }

    wide_length = (int)wcslen(wide_text);
    utf8_length = WideCharToMultiByte(
        CP_UTF8,
        WC_ERR_INVALID_CHARS,
        wide_text,
        wide_length,
        NULL,
        0,
        NULL,
        NULL);
    if (utf8_length > 0) {
        utf8_text = (char *)HeapAlloc(
            GetProcessHeap(),
            0,
            (SIZE_T)utf8_length);
        if (utf8_text != NULL) {
            if (WideCharToMultiByte(
                    CP_UTF8,
                    WC_ERR_INVALID_CHARS,
                    wide_text,
                    wide_length,
                    utf8_text,
                    utf8_length,
                    NULL,
                    NULL) == utf8_length) {
                (void)nk_textedit_paste(edit, utf8_text, utf8_length);
            }
            HeapFree(GetProcessHeap(), 0, utf8_text);
        }
    }

    GlobalUnlock(clipboard_data);
    CloseClipboard();
}


int poe_window_read_clipboard_utf8(
    void *user_data,
    char *destination,
    size_t capacity)
{
    HANDLE clipboard_data;
    const wchar_t *wide_text;
    int wide_length;
    int utf8_length;
    int converted_length;
    int succeeded = 0;

    (void)user_data;

    if (destination == NULL || capacity == 0 || !OpenClipboard(NULL)) {
        return 0;
    }

    destination[0] = '\0';
    clipboard_data = GetClipboardData(CF_UNICODETEXT);
    if (clipboard_data == NULL) {
        CloseClipboard();
        return 0;
    }

    wide_text = (const wchar_t *)GlobalLock(clipboard_data);
    if (wide_text == NULL) {
        CloseClipboard();
        return 0;
    }

    wide_length = (int)wcslen(wide_text);
    utf8_length = WideCharToMultiByte(
        CP_UTF8,
        WC_ERR_INVALID_CHARS,
        wide_text,
        wide_length,
        NULL,
        0,
        NULL,
        NULL);

    if (utf8_length > 0 && (size_t)utf8_length < capacity) {
        converted_length = WideCharToMultiByte(
            CP_UTF8,
            WC_ERR_INVALID_CHARS,
            wide_text,
            wide_length,
            destination,
            utf8_length,
            NULL,
            NULL);
        if (converted_length == utf8_length) {
            destination[utf8_length] = '\0';
            succeeded = 1;
        } else {
            destination[0] = '\0';
        }
    }

    GlobalUnlock(clipboard_data);
    CloseClipboard();
    return succeeded;
}

void poe_window_configure_clipboard(struct nk_context *context)
{
    if (context == NULL) {
        return;
    }

    context->clip.userdata = nk_handle_ptr(NULL);
    context->clip.copy = poe_window_clipboard_copy;
    context->clip.paste = poe_window_clipboard_paste;
}

#define POE_WINDOW_CLASS_NAME L"FirefogPoe2PriceCheckerWindow"

static LRESULT CALLBACK poe_window_proc(
    HWND hwnd,
    UINT message,
    WPARAM wparam,
    LPARAM lparam)
{
    PoeWindow *window = (PoeWindow *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);

    if (message == WM_NCCREATE) {
        const CREATESTRUCTW *create_info = (const CREATESTRUCTW *)lparam;
        window = (PoeWindow *)create_info->lpCreateParams;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)window);
    }

    if (window == NULL) {
        return DefWindowProcW(hwnd, message, wparam, lparam);
    }

    switch (message) {
    case WM_GETMINMAXINFO: {
        MINMAXINFO *size_info = (MINMAXINFO *)lparam;
        size_info->ptMinTrackSize.x = 720;
        size_info->ptMinTrackSize.y = 560;
        return 0;
    }

    case WM_CLOSE:
        window->closing = 1;
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        window->hwnd = NULL;
        PostQuitMessage(0);
        return 0;

    case WM_NCDESTROY:
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        break;

    case WM_PAINT: {
        PAINTSTRUCT paint;
        HDC device_context = BeginPaint(hwnd, &paint);
        EndPaint(hwnd, &paint);
        (void)device_context;
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    default:
        break;
    }

    if (window->event_handler != NULL &&
        window->event_handler(
            window->event_handler_data,
            hwnd,
            message,
            wparam,
            lparam)) {
        return 0;
    }

    return DefWindowProcW(hwnd, message, wparam, lparam);
}

int poe_window_create(PoeWindow *window, const wchar_t *title)
{
    WNDCLASSEXW window_class;
    HINSTANCE instance;

    if (window == NULL || title == NULL) {
        return 0;
    }

    memset(window, 0, sizeof(*window));
    instance = GetModuleHandleW(NULL);

    memset(&window_class, 0, sizeof(window_class));
    window_class.cbSize = sizeof(window_class);
    window_class.lpfnWndProc = poe_window_proc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorW(NULL, IDC_ARROW);
    window_class.lpszClassName = POE_WINDOW_CLASS_NAME;

    if (!RegisterClassExW(&window_class) &&
        GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return 0;
    }

    window->hwnd = CreateWindowExW(
        0,
        POE_WINDOW_CLASS_NAME,
        title,
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        1100,
        720,
        NULL,
        NULL,
        instance,
        window);

    if (window->hwnd == NULL) {
        return 0;
    }

    ShowWindow(window->hwnd, SW_SHOW);
    UpdateWindow(window->hwnd);
    return 1;
}

void poe_window_events(PoeWindow *window)
{
    MSG message;

    if (window == NULL) {
        return;
    }

    while (PeekMessageW(&message, NULL, 0, 0, PM_REMOVE)) {
        if (message.message == WM_QUIT) {
            window->closing = 1;
            continue;
        }

        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
}

void poe_window_destroy(PoeWindow *window)
{
    if (window == NULL) {
        return;
    }

    if (window->hwnd != NULL) {
        DestroyWindow(window->hwnd);
        window->hwnd = NULL;
    }

    window->event_handler = NULL;
    window->event_handler_data = NULL;
}

void poe_window_set_event_handler(
    PoeWindow *window,
    PoeWindowEventHandler handler,
    void *user_data)
{
    if (window == NULL) {
        return;
    }

    window->event_handler = handler;
    window->event_handler_data = user_data;
}
