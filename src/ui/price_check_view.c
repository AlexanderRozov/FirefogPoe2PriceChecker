#include "ui/price_check_view.h"

#include <string.h>
#include <wchar.h>
#include <wctype.h>

#define POE_ID_ITEM_INPUT 1001
#define POE_ID_CHECK_BUTTON 1002
#define POE_ID_PASTE_BUTTON 1003
#define POE_ID_CLEAR_BUTTON 1004

static HWND poe_view_create_label(
    HWND parent,
    const wchar_t *text,
    int identifier,
    HFONT font)
{
    HWND label = CreateWindowExW(
        0,
        L"STATIC",
        text,
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        0,
        0,
        0,
        0,
        parent,
        (HMENU)(INT_PTR)identifier,
        GetModuleHandleW(NULL),
        NULL);

    if (label != NULL && font != NULL) {
        SendMessageW(label, WM_SETFONT, (WPARAM)font, TRUE);
    }

    return label;
}

static HWND poe_view_create_button(
    HWND parent,
    const wchar_t *text,
    int identifier,
    HFONT font)
{
    HWND button = CreateWindowExW(
        0,
        L"BUTTON",
        text,
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
        0,
        0,
        0,
        0,
        parent,
        (HMENU)(INT_PTR)identifier,
        GetModuleHandleW(NULL),
        NULL);

    if (button != NULL && font != NULL) {
        SendMessageW(button, WM_SETFONT, (WPARAM)font, TRUE);
    }

    return button;
}

int poe_price_check_view_create(PoePriceCheckView *view, HWND parent)
{
    if (view == NULL || parent == NULL) {
        return 0;
    }

    memset(view, 0, sizeof(*view));

    view->body_font = CreateFontW(
        -18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    view->title_font = CreateFontW(
        -25, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");

    if (view->body_font == NULL || view->title_font == NULL) {
        poe_price_check_view_destroy(view);
        return 0;
    }

    view->title_label = poe_view_create_label(
        parent, L"PRICE CHECK", 1010, view->title_font);
    view->description_label = poe_view_create_label(
        parent,
        L"Paste an item description to inspect its market value.",
        1011,
        view->body_font);
    view->input_label = poe_view_create_label(
        parent, L"ITEM DESCRIPTION", 1012, view->body_font);

    view->item_input = CreateWindowExW(
        WS_EX_CLIENTEDGE,
        L"EDIT",
        L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE |
            ES_AUTOVSCROLL | ES_WANTRETURN | WS_VSCROLL,
        0,
        0,
        0,
        0,
        parent,
        (HMENU)(INT_PTR)POE_ID_ITEM_INPUT,
        GetModuleHandleW(NULL),
        NULL);

    if (view->item_input != NULL) {
        SendMessageW(view->item_input, WM_SETFONT, (WPARAM)view->body_font, TRUE);
        SendMessageW(view->item_input, EM_SETLIMITTEXT, 65535, 0);
    }

    view->check_button = poe_view_create_button(
        parent, L"Check price", POE_ID_CHECK_BUTTON, view->body_font);
    view->paste_button = poe_view_create_button(
        parent, L"Paste", POE_ID_PASTE_BUTTON, view->body_font);
    view->clear_button = poe_view_create_button(
        parent, L"Clear", POE_ID_CLEAR_BUTTON, view->body_font);
    view->status_label = poe_view_create_label(
        parent,
        L"Ready. Pricing service integration is not connected yet.",
        1013,
        view->body_font);
    view->result_panel = poe_view_create_label(
        parent,
        L"PRICE ESTIMATE\n\nNo item checked yet.",
        1014,
        view->body_font);

    if (view->title_label == NULL ||
        view->description_label == NULL ||
        view->input_label == NULL ||
        view->item_input == NULL ||
        view->check_button == NULL ||
        view->paste_button == NULL ||
        view->clear_button == NULL ||
        view->status_label == NULL ||
        view->result_panel == NULL) {
        poe_price_check_view_destroy(view);
        return 0;
    }

    poe_price_check_view_layout(view, 1100, 720);
    return 1;
}

void poe_price_check_view_layout(PoePriceCheckView *view, int width, int height)
{
    const int margin = 32;
    const int content_width = width - margin * 2;
    const int action_y = 270;
    const int action_height = 38;

    if (view == NULL || content_width <= 0) {
        return;
    }

    MoveWindow(view->title_label, margin, 28, content_width, 38, TRUE);
    MoveWindow(view->description_label, margin, 72, content_width, 28, TRUE);
    MoveWindow(view->input_label, margin, 118, content_width, 24, TRUE);
    MoveWindow(view->item_input, margin, 146, content_width, 108, TRUE);

    MoveWindow(view->check_button, margin, action_y, 150, action_height, TRUE);
    MoveWindow(view->paste_button, margin + 162, action_y, 90, action_height, TRUE);
    MoveWindow(view->clear_button, margin + 262, action_y, 90, action_height, TRUE);

    MoveWindow(view->status_label, margin, action_y + 52, content_width, 28, TRUE);
    {
        const int result_height = height - action_y - 126;
        MoveWindow(
            view->result_panel,
            margin,
            action_y + 94,
            content_width,
            result_height > 80 ? result_height : 80,
            TRUE);
    }
}

static int poe_view_paste_from_clipboard(HWND owner, HWND destination)
{
    HANDLE clipboard_data;
    const wchar_t *clipboard_text;
    wchar_t *copy;
    SIZE_T length;
    int succeeded = 0;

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
    copy = (wchar_t *)HeapAlloc(
        GetProcessHeap(),
        0,
        (length + 1) * sizeof(wchar_t));

    if (copy != NULL) {
        memcpy(copy, clipboard_text, (length + 1) * sizeof(wchar_t));
        SetWindowTextW(destination, copy);
        HeapFree(GetProcessHeap(), 0, copy);
        succeeded = 1;
    }

    GlobalUnlock(clipboard_data);
    CloseClipboard();
    return succeeded;
}

static int poe_view_has_item_text(HWND input)
{
    int text_length;
    wchar_t *text;
    int has_content = 0;
    int index;

    text_length = GetWindowTextLengthW(input);
    if (text_length <= 0) {
        return 0;
    }

    text = (wchar_t *)HeapAlloc(
        GetProcessHeap(),
        HEAP_ZERO_MEMORY,
        ((SIZE_T)text_length + 1) * sizeof(wchar_t));
    if (text == NULL) {
        return 0;
    }

    GetWindowTextW(input, text, text_length + 1);
    for (index = 0; index < text_length; ++index) {
        if (!iswspace((wint_t)text[index])) {
            has_content = 1;
            break;
        }
    }

    HeapFree(GetProcessHeap(), 0, text);
    return has_content;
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
        if (!poe_view_paste_from_clipboard(
                GetParent(view->item_input),
                view->item_input)) {
            SetWindowTextW(view->status_label, L"Clipboard does not contain text.");
        } else {
            SetWindowTextW(view->status_label, L"Item text pasted from clipboard.");
        }
        return 1;
    }

    if (control == view->clear_button) {
        SetWindowTextW(view->item_input, L"");
        SetWindowTextW(view->status_label, L"Input cleared.");
        SetWindowTextW(
            view->result_panel,
            L"PRICE ESTIMATE\n\nNo item checked yet.");
        SetFocus(view->item_input);
        return 1;
    }

    if (control == view->check_button) {
        if (!poe_view_has_item_text(view->item_input)) {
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
    HWND controls[9];
    size_t index;

    if (view == NULL) {
        return;
    }

    controls[0] = view->title_label;
    controls[1] = view->description_label;
    controls[2] = view->input_label;
    controls[3] = view->item_input;
    controls[4] = view->check_button;
    controls[5] = view->paste_button;
    controls[6] = view->clear_button;
    controls[7] = view->status_label;
    controls[8] = view->result_panel;

    for (index = 0; index < sizeof(controls) / sizeof(controls[0]); ++index) {
        if (controls[index] != NULL) {
            DestroyWindow(controls[index]);
        }
    }

    if (view->body_font != NULL) {
        DeleteObject(view->body_font);
    }
    if (view->title_font != NULL) {
        DeleteObject(view->title_font);
    }

    memset(view, 0, sizeof(*view));
}

int poe_price_check_view_draw_item(
    PoePriceCheckView *view,
    const DRAWITEMSTRUCT *draw_item)
{
    HBRUSH background_brush;
    HBRUSH border_brush;
    HFONT font;
    HGDIOBJ previous_font;
    RECT text_rect;
    COLORREF background_color;
    COLORREF border_color;
    COLORREF text_color;
    wchar_t caption[64];
    int is_primary;

    if (view == NULL || draw_item == NULL || draw_item->CtlType != ODT_BUTTON) {
        return 0;
    }

    is_primary = draw_item->hwndItem == view->check_button;
    background_color = is_primary ? RGB(201, 154, 69) : RGB(40, 45, 52);
    border_color = is_primary ? RGB(217, 173, 92) : RGB(56, 62, 71);
    text_color = is_primary ? RGB(23, 25, 29) : RGB(229, 231, 235);

    if ((draw_item->itemState & ODS_DISABLED) != 0) {
        background_color = RGB(45, 48, 54);
        border_color = RGB(56, 62, 71);
        text_color = RGB(115, 123, 134);
    } else if ((draw_item->itemState & ODS_SELECTED) != 0) {
        background_color = is_primary ? RGB(169, 126, 51) : RGB(32, 35, 41);
    } else if ((draw_item->itemState & ODS_HOTLIGHT) != 0) {
        background_color = is_primary ? RGB(217, 173, 92) : RGB(49, 55, 64);
    }

    background_brush = CreateSolidBrush(background_color);
    border_brush = CreateSolidBrush(border_color);
    if (background_brush == NULL || border_brush == NULL) {
        if (background_brush != NULL) {
            DeleteObject(background_brush);
        }
        if (border_brush != NULL) {
            DeleteObject(border_brush);
        }
        return 0;
    }

    FillRect(draw_item->hDC, &draw_item->rcItem, background_brush);
    FrameRect(draw_item->hDC, &draw_item->rcItem, border_brush);

    GetWindowTextW(draw_item->hwndItem, caption, (int)(sizeof(caption) / sizeof(caption[0])));
    text_rect = draw_item->rcItem;
    InflateRect(&text_rect, -8, -4);

    SetBkMode(draw_item->hDC, TRANSPARENT);
    SetTextColor(draw_item->hDC, text_color);
    font = view->body_font;
    previous_font = SelectObject(draw_item->hDC, font);
    DrawTextW(
        draw_item->hDC,
        caption,
        -1,
        &text_rect,
        DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    if (previous_font != NULL) {
        SelectObject(draw_item->hDC, previous_font);
    }

    if ((draw_item->itemState & ODS_FOCUS) != 0) {
        RECT focus_rect = draw_item->rcItem;
        InflateRect(&focus_rect, -4, -4);
        DrawFocusRect(draw_item->hDC, &focus_rect);
    }

    DeleteObject(background_brush);
    DeleteObject(border_brush);
    return 1;
}
