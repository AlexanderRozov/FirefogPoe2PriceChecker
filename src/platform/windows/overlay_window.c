#include "platform/windows/overlay_window.h"

#include <stdio.h>
#include <string.h>

#define POE_OVERLAY_CLASS_NAME L"FirefogPoe2PriceCheckerOverlay"
#define POE_OVERLAY_WIDTH 420
#define POE_OVERLAY_HEIGHT 190

static int poe_overlay_utf8_to_wide(const char *source, wchar_t *destination, int capacity)
{
    int length;
    if (source == NULL || destination == NULL || capacity <= 0) return 0;
    length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, source, -1, destination, capacity);
    if (length <= 0) destination[0] = L'\0';
    return length > 0;
}

static void poe_overlay_draw_text(HDC dc, const RECT *bounds, const char *text,
    COLORREF color, UINT format)
{
    wchar_t wide_text[512];
    RECT rect = *bounds;
    if (!poe_overlay_utf8_to_wide(text, wide_text, (int)(sizeof(wide_text) / sizeof(wide_text[0]))))
        return;
    SetTextColor(dc, color);
    DrawTextW(dc, wide_text, -1, &rect, format | DT_NOPREFIX | DT_END_ELLIPSIS);
}

static LRESULT CALLBACK poe_overlay_window_proc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
{
    PoeOverlayWindow *overlay = (PoeOverlayWindow *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    if (message == WM_NCCREATE) {
        const CREATESTRUCTW *create_info = (const CREATESTRUCTW *)lparam;
        overlay = (PoeOverlayWindow *)create_info->lpCreateParams;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)overlay);
    }
    if (overlay == NULL) return DefWindowProcW(hwnd, message, wparam, lparam);

    switch (message) {
    case WM_NCHITTEST:
        if (overlay->application != NULL && overlay->application->settings.overlay_click_through)
            return HTTRANSPARENT;
        return HTCAPTION;
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_DPICHANGED: {
        const RECT *suggested = (const RECT *)lparam;
        if (overlay->application != NULL && suggested != NULL) {
            overlay->application->settings.overlay_x = suggested->left;
            overlay->application->settings.overlay_y = suggested->top;
            SetWindowPos(hwnd, HWND_TOPMOST, suggested->left, suggested->top,
                suggested->right - suggested->left, suggested->bottom - suggested->top,
                SWP_NOACTIVATE | SWP_NOZORDER);
            poe_overlay_window_apply_settings(overlay);
        }
        return 0;
    }
    case WM_EXITSIZEMOVE:
        if (overlay->application != NULL) {
            RECT bounds;
            if (GetWindowRect(hwnd, &bounds)) {
                overlay->application->settings.overlay_x = bounds.left;
                overlay->application->settings.overlay_y = bounds.top;
            }
        }
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT paint;
        HDC dc = BeginPaint(hwnd, &paint);
        RECT client;
        HBRUSH background = CreateSolidBrush(RGB(23, 25, 29));
        HPEN border = CreatePen(PS_SOLID, 1, RGB(75, 82, 94));
        HGDIOBJ old_brush;
        HGDIOBJ old_pen;
        HGDIOBJ old_font = NULL;
        HFONT body_font;
        HFONT title_font;
        UINT dpi;
        RECT text_rect;
        int line = 0;
        PoeApplicationState *application = overlay->application;

        GetClientRect(hwnd, &client);
        old_brush = SelectObject(dc, background);
        old_pen = SelectObject(dc, border);
        RoundRect(dc, client.left, client.top, client.right, client.bottom, 12, 12);
        SelectObject(dc, old_brush);
        SelectObject(dc, old_pen);
        DeleteObject(background);
        DeleteObject(border);
        SetBkMode(dc, TRANSPARENT);
        dpi = GetDpiForWindow(hwnd);
        body_font = CreateFontW(-MulDiv(9, (int)dpi, 72), 0, 0, 0, FW_NORMAL,
            FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        title_font = CreateFontW(-MulDiv(10, (int)dpi, 72), 0, 0, 0, FW_SEMIBOLD,
            FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        if (title_font != NULL) old_font = SelectObject(dc, title_font);

        text_rect.left = 18;
        text_rect.right = client.right - 18;
        text_rect.top = 14;
        text_rect.bottom = 40;
        poe_overlay_draw_text(dc, &text_rect, "FIREF0G  /  PATH OF EXILE 2",
            RGB(220, 174, 91), DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        if (body_font != NULL) {
            if (old_font != NULL) SelectObject(dc, old_font);
            old_font = SelectObject(dc, body_font);
        }

        if (application != NULL && application->settings.overlay_show_item_info) {
            text_rect.top = 48 + line * 25;
            text_rect.bottom = text_rect.top + 24;
            if (application->has_selected_item) {
                poe_overlay_draw_text(dc, &text_rect, application->selected_item.name,
                    RGB(238, 240, 244), DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                ++line;
                text_rect.top = 48 + line * 25;
                text_rect.bottom = text_rect.top + 24;
                poe_overlay_draw_text(dc, &text_rect, application->selected_item.base_type,
                    RGB(165, 174, 186), DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            } else {
                poe_overlay_draw_text(dc, &text_rect, "No item selected",
                    RGB(165, 174, 186), DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            }
            ++line;
        }

        if (application != NULL && application->settings.overlay_show_price_check) {
            text_rect.top = 48 + line * 25;
            text_rect.bottom = text_rect.top + 24;
            poe_overlay_draw_text(dc, &text_rect, "Price lookup: market provider is not connected",
                RGB(165, 174, 186), DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            ++line;
        }

        if (application != NULL && application->settings.overlay_show_status) {
            text_rect.top = 48 + line * 25;
            text_rect.bottom = text_rect.top + 24;
            poe_overlay_draw_text(dc, &text_rect, application->status,
                RGB(145, 154, 166), DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        }

        if (old_font != NULL) SelectObject(dc, old_font);
        if (body_font != NULL) DeleteObject(body_font);
        if (title_font != NULL) DeleteObject(title_font);
        EndPaint(hwnd, &paint);
        return 0;
    }
    case WM_CLOSE:
        if (overlay->application != NULL)
            overlay->application->settings.overlay_enabled = 0;
        ShowWindow(hwnd, SW_HIDE);
        return 0;
    case WM_NCDESTROY:
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        break;
    default:
        break;
    }
    return DefWindowProcW(hwnd, message, wparam, lparam);
}

int poe_overlay_window_create(PoeOverlayWindow *overlay, PoeApplicationState *application)
{
    WNDCLASSEXW window_class;
    HINSTANCE instance;
    DWORD extended_style = WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
    if (overlay == NULL || application == NULL) return 0;
    memset(overlay, 0, sizeof(*overlay));
    overlay->application = application;
    instance = GetModuleHandleW(NULL);

    memset(&window_class, 0, sizeof(window_class));
    window_class.cbSize = sizeof(window_class);
    window_class.lpfnWndProc = poe_overlay_window_proc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorW(NULL, IDC_ARROW);
    window_class.lpszClassName = POE_OVERLAY_CLASS_NAME;
    if (!RegisterClassExW(&window_class) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return 0;

    overlay->hwnd = CreateWindowExW(extended_style, POE_OVERLAY_CLASS_NAME,
        L"Firefog PoE2 Overlay", WS_POPUP,
        application->settings.overlay_x, application->settings.overlay_y,
        POE_OVERLAY_WIDTH, POE_OVERLAY_HEIGHT,
        NULL, NULL, instance, overlay);
    if (overlay->hwnd == NULL) return 0;
    poe_overlay_window_apply_settings(overlay);
    poe_overlay_window_refresh(overlay);
    return 1;
}

void poe_overlay_window_apply_settings(PoeOverlayWindow *overlay)
{
    PoeAppConfig *settings;
    LONG_PTR extended_style;
    UINT dpi;
    int width;
    int height;
    BYTE opacity;
    if (overlay == NULL || overlay->hwnd == NULL || overlay->application == NULL) return;
    settings = &overlay->application->settings;

    extended_style = GetWindowLongPtrW(overlay->hwnd, GWL_EXSTYLE);
    if (settings->overlay_click_through) extended_style |= WS_EX_TRANSPARENT;
    else extended_style &= ~((LONG_PTR)WS_EX_TRANSPARENT);
    SetWindowLongPtrW(overlay->hwnd, GWL_EXSTYLE, extended_style);

    dpi = GetDpiForWindow(overlay->hwnd);
    width = MulDiv(POE_OVERLAY_WIDTH, (int)dpi, 96);
    height = MulDiv(POE_OVERLAY_HEIGHT, (int)dpi, 96);
    SetWindowPos(overlay->hwnd, HWND_TOPMOST, settings->overlay_x, settings->overlay_y,
        width, height, SWP_NOACTIVATE | SWP_FRAMECHANGED);
    {
        HRGN region = CreateRoundRectRgn(0, 0, width + 1, height + 1, 18, 18);
        if (region != NULL && !SetWindowRgn(overlay->hwnd, region, TRUE))
            DeleteObject(region);
    }

    opacity = (BYTE)(settings->overlay_opacity * 255.0f + 0.5f);
    SetLayeredWindowAttributes(overlay->hwnd, 0, opacity, LWA_ALPHA);
    if (settings->overlay_enabled) ShowWindow(overlay->hwnd, SW_SHOWNOACTIVATE);
    else ShowWindow(overlay->hwnd, SW_HIDE);
    InvalidateRect(overlay->hwnd, NULL, TRUE);
}

void poe_overlay_window_refresh(PoeOverlayWindow *overlay)
{
    char snapshot[sizeof(overlay->last_snapshot)];
    PoeApplicationState *application;
    const char *item_name = "";
    const char *item_base = "";
    if (overlay == NULL || overlay->hwnd == NULL || overlay->application == NULL) return;
    application = overlay->application;
    if (application->has_selected_item) {
        item_name = application->selected_item.name;
        item_base = application->selected_item.base_type;
    }
    (void)snprintf(snapshot, sizeof(snapshot), "%llu|%d|%s|%s|%s",
        application->history_revision, application->has_selected_item, application->status, item_name, item_base);
    if (strcmp(snapshot, overlay->last_snapshot) != 0) {
        (void)snprintf(overlay->last_snapshot, sizeof(overlay->last_snapshot), "%s", snapshot);
        InvalidateRect(overlay->hwnd, NULL, TRUE);
    }
}

void poe_overlay_window_destroy(PoeOverlayWindow *overlay)
{
    if (overlay == NULL) return;
    if (overlay->hwnd != NULL) {
        DestroyWindow(overlay->hwnd);
        overlay->hwnd = NULL;
    }
    overlay->application = NULL;
}
