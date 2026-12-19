#ifndef POE_PRICE_CHECK_VIEW_H
#define POE_PRICE_CHECK_VIEW_H

#include <windows.h>

typedef struct PoePriceCheckView {
    HWND title_label;
    HWND description_label;
    HWND input_label;
    HWND item_input;
    HWND status_label;
    HWND result_panel;
    HWND check_button;
    HWND paste_button;
    HWND clear_button;
    HFONT body_font;
    HFONT title_font;
} PoePriceCheckView;

int poe_price_check_view_create(PoePriceCheckView *view, HWND parent);
void poe_price_check_view_layout(PoePriceCheckView *view, int width, int height);
void poe_price_check_view_destroy(PoePriceCheckView *view);
int poe_price_check_view_handle_command(PoePriceCheckView *view, HWND control, WORD notification);
int poe_price_check_view_draw_item(PoePriceCheckView *view, const DRAWITEMSTRUCT *draw_item);

#endif
