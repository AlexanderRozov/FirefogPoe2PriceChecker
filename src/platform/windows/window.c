#include "platform/windows/window.h"

#include <string.h>

#define POE_WINDOW_CLASS_NAME L"FirefogPoe2PriceCheckerWindow"
#define POE_WINDOW_BACKGROUND RGB(23, 25, 29)
#define POE_WINDOW_TEXT RGB(229, 231, 235)

static void poe_window_release_brushes(PoeWindow *window)
{
    if (window->background_brush != NULL) {
        DeleteObject(window->background_brush);
        window->background_brush = NULL;
    }
    if (window->input_brush != NULL) {
        DeleteObject(window->input_brush);
        window->input_brush = NULL;
    }
    if (window->panel_brush != NULL) {
        DeleteObject(window->panel_brush);
        window->panel_brush = NULL;
    }
}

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

    case WM_CREATE:
        if (!poe_price_check_view_create(&window->price_check_view, hwnd)) {
            return -1;
        }
        return 0;

    case WM_SIZE:
        poe_price_check_view_layout(
            &window->price_check_view,
            (int)LOWORD(lparam),
            (int)HIWORD(lparam));
        return 0;

    case WM_COMMAND:
        if (poe_price_check_view_handle_command(
                &window->price_check_view,
                (HWND)lparam,
                HIWORD(wparam))) {
            return 0;
        }
        break;

    case WM_DRAWITEM:
        if (poe_price_check_view_draw_item(
                &window->price_check_view,
                (const DRAWITEMSTRUCT *)lparam)) {
            return TRUE;
        }
        break;

    case WM_CTLCOLORSTATIC: {
        HDC device_context = (HDC)wparam;
        HWND control = (HWND)lparam;

        SetTextColor(device_context, POE_WINDOW_TEXT);
        if (control == window->price_check_view.result_panel) {
            SetBkColor(device_context, RGB(32, 35, 41));
            SetBkMode(device_context, OPAQUE);
            return (LRESULT)window->panel_brush;
        }

        SetBkColor(device_context, POE_WINDOW_BACKGROUND);
        SetBkMode(device_context, TRANSPARENT);
        return (LRESULT)window->background_brush;
    }

    case WM_CTLCOLOREDIT: {
        HDC device_context = (HDC)wparam;
        SetTextColor(device_context, POE_WINDOW_TEXT);
        SetBkColor(device_context, RGB(18, 20, 24));
        SetBkMode(device_context, OPAQUE);
        return (LRESULT)window->input_brush;
    }

    case WM_ERASEBKGND: {
        RECT client_rect;
        if (GetClientRect(hwnd, &client_rect)) {
            FillRect((HDC)wparam, &client_rect, window->background_brush);
        }
        return 1;
    }

    case WM_CLOSE:
        window->closing = 1;
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        poe_price_check_view_destroy(&window->price_check_view);
        window->hwnd = NULL;
        PostQuitMessage(0);
        return 0;

    case WM_NCDESTROY:
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        poe_window_release_brushes(window);
        break;

    default:
        break;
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

    window_class = (WNDCLASSEXW){ 0 };
    window_class.cbSize = sizeof(window_class);
    window_class.lpfnWndProc = poe_window_proc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorW(NULL, IDC_ARROW);
    window_class.lpszClassName = POE_WINDOW_CLASS_NAME;

    if (!RegisterClassExW(&window_class) &&
        GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return 0;
    }

    window->background_brush = CreateSolidBrush(POE_WINDOW_BACKGROUND);
    window->input_brush = CreateSolidBrush(RGB(18, 20, 24));
    window->panel_brush = CreateSolidBrush(RGB(32, 35, 41));
    if (window->background_brush == NULL ||
        window->input_brush == NULL ||
        window->panel_brush == NULL) {
        poe_window_release_brushes(window);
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
        poe_window_release_brushes(window);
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

    poe_window_release_brushes(window);
}
