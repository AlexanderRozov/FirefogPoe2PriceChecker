#ifndef POE_WINDOW_H
#define POE_WINDOW_H

#include <windows.h>

#include "ui/price_check_view.h"

typedef struct PoeWindow {
    HWND hwnd;
    HBRUSH background_brush;
    HBRUSH input_brush;
    HBRUSH panel_brush;
    PoePriceCheckView price_check_view;
    int closing;
} PoeWindow;

int poe_window_create(PoeWindow *window, const wchar_t *title);
void poe_window_events(PoeWindow *window);
void poe_window_destroy(PoeWindow *window);

#endif
