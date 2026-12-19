#ifndef POE_PRICE_CHECK_VIEW_H
#define POE_PRICE_VIEW_H

#include <windows.h>

typedef struct PoePriceCheckView {
    HWND item_input;
    HWND status_label;
    HWND result_panel;
    HWND check_button;
    HWND paste_button;
    HWND clear_button;
} PoePriceCheckView;

int poe_price_check_view_create(PoePriceCheckView *view, HWND parent);
void poe_price_check_view_layout(PoePriceCheckView *view, int width, int height);
void poe_price_check_view_destroy(PoePriceCheckView *view);
int poe_price_check_view_handle_command(PoePriceCheckView *view, HWND control, WORD notification);

#endif
