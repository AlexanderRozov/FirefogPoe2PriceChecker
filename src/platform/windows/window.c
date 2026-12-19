#include "platform/windows/window.h"

#include <string.h>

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
