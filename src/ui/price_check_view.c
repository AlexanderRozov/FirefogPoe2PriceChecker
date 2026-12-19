#include "ui/price_check_view.h"

#include <string.h>

#define POE_ID_ITEM_INPUT 1001
#define POE_ID_CHECK_BUTTON 1002
#define POE_ID_PASTE_BUTTON 1003
#define POE_ID_CLEAR_BUTTON 1004

#define POE_COLOR_WINDOW RGB(23, 25, 29)
#define POE_COLOR_PANEL RGB(32, 35, 41)
#define POE_COLOR_TEXT RGB(229, 231, 235)
#define POE_COLOR_MUTED RGB(161, 167, 176)
#define POE_COLOR_ACCENT RGB(201, 154, 69)

static HFONT poe_view_create_font(int height, int weight)
{
    return CreateFontW(
        height, 0, 0, 0, weight, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
}

static HWND poe_view_create_label(HWND parent, const wchar_t *text, int id, HFONT font)
{
    HWND control = CreateWindowExW(
        0, L"STATIC", text,
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        0, 0, 0, 0, parent, (HMENU)(INT_PTR)id,
        GetModuleHandleW(NULL), NULL);

    if (control != NULL && font != NULL) {
        SendMessageW(control, WM_SETFONT, (WPARAM)font, TRUE);
    }

    return control;
}

int poe_price_check_view_create(PoePriceCheckView *view, HWND parent)
{
    HFONT body_font;
    HFONT title_font;

    if (view == NULL || parent == NULL) {
        return 0;
    }

    memset(view, 0, sizeof(*view));
    body_font = poe_view_create_font(-18, FW_NORMAL);
    title_font = poe_view_create_font(-25, FW_SEMIBOLD);

    poe_view_create_label(parent, L"PRICE CHECK", 1010, title_font);
    poe_view_create_label(
        parent,
        L"Paste an item description to inspect its market value.",
        1011,
        body_font);
    poe_view_create_label(parent, L"ITEM DESCRIPTION", 1012, body_font);

    view->item_input = CreateWindowExW(
        WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE |
            ES_AUTOVSCROLL | ES_WANTRETURN | WS_VSCROLL,
        0, 0, 0, 0, parent, (HMENU)(INT_PTR)POE_ID_ITEM_INPUT,
        GetModuleHandleW(NULL), NULL);

    view->check_button = CreateWindowExW(
        0, L"BUTTON", L"Check price",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        0, 0, 0, 0, parent, (HMENU)(INT_PTR)POE_ID_CHECK_BUTTON,
        GetModuleHandleW(NULL), NULL);

    view->paste_button = CreateWindowExW(
        0, L"BUTTON", L"Paste",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        0, 0, 0, 0, parent, (HMENU)(INT_PTR)POE_ID_PASTE_BUTTON,
        GetModuleHandleW(NULL), NULL);

    view->clear_button = CreateWindowExW(
        0, L"BUTTON", L"Clear",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        0, 0, 0, 0, parent, (HMENU)(INT_PTR)POE_ID_CLEAR_BUTTON,
        GetModuleHandleW(NULL), NULL);

    view->status_label = poe_view_create_label(
        parent,
        L"Ready. Pricing service integration is not connected yet.",
        1013,
        body_font);

    view->result_panel = poe_view_create_label(
        parent,
        L"PRICE ESTIMATE\n\nNo item checked yet.",
        1014,
        body_font);

    if (view->item_input == NULL || view->check_button == NULL ||
        view->paste_button == NULL || view->clear_button == NULL ||
        view->status_label == NULL || view->result_panel == NULL) {
        poe_price_check_view_destroy(view);
        return 0;
    }

    SendMessageW(view->item_input, WM_SETFONT, (WPARAM)body_font, TRUE);
    SendMessageW(view->check_button, WM_SETFONT, (WPARAM)body_font, TRUE);
    SendMessageW(view->paste_button, WM_SETFONT, (WPARAM)body_font, TRUE);
    SendMessageW(view->clear_button, WM_SETFONT, (WPARAM)body_font, TRUE);

    poe_price_check_view_layout(view, 1100, 720);
    return 1;
}

void poe_price_check_view_layout(PoePriceCheckView *view, int width, int height)
{
    const int margin = 32;
    const int content_width = width - margin * 2;
    const int button_y = 270;
    const int button_height = 38;

    if (view == NULL || content_width <= 0) {
        return;
    }

    if (view->item_input != NULL) {
        MoveWindow(view->item_input, margin, 150, content_width, 105, TRUE);
    }

    if (view->check_button != NULL) {
        MoveWindow(view->check_button, margin, button_y, 150, button_height, TRUE);
    }
    if (view->paste_button != NULL) {
        MoveWindow(view->paste_button, margin + 162, button_y, 90, button_height, TRUE);
    }
    if (view->clear_button != NULL) {
        MoveWindow(view->clear_button, margin + 262, button_y, 90, button_height, TRUE);
    }
    if (view->status_label != NULL) {
        MoveWindow(view->status_label, margin, button_y + 55, content_width, 28, TRUE);
    }
    if (view->result_panel != NULL) {
        MoveWindow(view->result_panel, margin, button_y + 100, content_width, height - button_y - 132, TRUE);
    }

    (void)height;
}

static int poe_view_paste_from_clipboard(HWND owner, HWND destination)
{
    HANDLE clipboard_data;
    const wchar_t *clipboard_text;
    wchar_t *copy;
    SIZE_T length;

    if (!OpenClipboard(owner)) {
        return 0;
    }

    clipboard_data = GetClipboardData(CF_UNICODETEXT);
    if (clipboard_data == NULL) {
        CloseClipboard();
        return 0;
    }

    clipboard_text = (const wchar_t *)GlobalLock(clipboard_data);
    if (clipboard_text == NULL) {
        CloseClipboard();
        return 0;
    }

    length = wcslen(clipboard_text);
    copy = (wchar_t *)HeapAlloc(GetProcessHeap(), 0, (length + 1) * sizeof(wchar_t));
    if (copy != NULL) {
        memcpy(copy, clipboard_text, (length + 1) * sizeof(wchar_t));
        SetWindowTextW(destination, copy);
        HeapFree(GetProcessHeap(), 0, copy);
    }

    GlobalUnlock(clipboard_data);
    CloseClipboard();
    return copy != NULL;
}

int poe_price_check_view_handle_command(
    PoePriceCheckView *view,
    HWND control,
    WORD notification)
{
    if (view == NULL || notification != BN_CLICKED) {
        return 0;
    }

    if (control == view->paste_button) {
        if (!poe_view_paste_from_clipboard(GetParent(view->item_input), view->item_input)) {
            SetWindowTextW(view->status_label, L"Clipboard does not contain text.");
        } else {
            SetWindowTextW(view->status_label, L"Item text pasted from clipboard.");
        }
        return 1;
    }

    if (control == view->clear_button) {
        SetWindowTextW(view->item_input, L"");
        SetWindowTextW(view->status_label, L"Input cleared.");
        SetWindowTextW(view->result_panel, L"PRICE ESTIMATE\n\nNo item checked yet.");
        SetFocus(view->item_input);
        return 1;
    }

    if (control == view->check_button) {
        int length = GetWindowTextLengthW(view->item_input);
        if (length == 0) {
            SetWindowTextW(view->status_label, L"Paste an item description first.");
        } else {
            SetWindowTextW(
                view->status_label,
                L"Item captured. Market pricing provider will be connected in a later step.");
            SetWindowTextW(
                view->result_panel,
                L"PRICE ESTIMATE\n\nPricing provider is not configured. No price has been estimated.");
        }
        return 1;
    }

    return 0;
}

void poe_price_check_view_destroy(PoePriceCheckView *view)
{
    HWND controls[] = {
        view != NULL ? view->item_input : NULL,
        view != NULL ? view->check_button : NULL,
        view != NULL ? view->paste_button : NULL,
        view != NULL ? view->clear_button : NULL,
        view != NULL ? view->status_label : NULL,
        view != NULL ? view->result_panel : NULL
    };
    size_t index;

    if (view == NULL) {
        return;
    }

    for (index = 0; index < sizeof(controls) / sizeof(controls[0]); ++index) {
        if (controls[index] != NULL) {
            DestroyWindow(controls[index]);
        }
    }

    memset(view, 0, sizeof(*view));
}
