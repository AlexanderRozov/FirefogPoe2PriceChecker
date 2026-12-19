#ifndef POE_OVERLAY_WINDOW_H
#define POE_OVERLAY_WINDOW_H

#include <windows.h>
#include "application/application.h"

typedef struct PoeOverlayWindow {
    HWND hwnd;
    PoeApplicationState *application;
    char last_snapshot[768];
} PoeOverlayWindow;

int poe_overlay_window_create(PoeOverlayWindow *overlay, PoeApplicationState *application);
void poe_overlay_window_apply_settings(PoeOverlayWindow *overlay);
void poe_overlay_window_refresh(PoeOverlayWindow *overlay);
void poe_overlay_window_destroy(PoeOverlayWindow *overlay);

#endif
