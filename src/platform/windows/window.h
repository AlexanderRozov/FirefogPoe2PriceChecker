#ifndef POE_WINDOW_H
#define POE_WINDOW_H

#include <windows.h>
#include <stddef.h>
#include "core/config.h"

typedef int (*PoeWindowEventHandler)(void *user_data, HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam);
struct nk_context;

#define POE_WINDOW_MESSAGE_TRAY (WM_APP + 1)
#define POE_WINDOW_MESSAGE_OPEN_SETTINGS (WM_APP + 2)
#define POE_WINDOW_HOTKEY_ID_BASE 0x4100

void poe_window_configure_clipboard(struct nk_context *context);
int poe_window_read_clipboard_utf8(void *user_data, char *destination, size_t capacity);

typedef struct PoeWindow {
    HWND hwnd;
    UINT dpi;
    int closing;
    int tray_added;
    int minimize_to_tray;
    int close_to_tray;
    int always_on_top;
    unsigned int hotkey_registration_errors;
    int hotkey_capture_mode;
    int has_applied_settings;
    PoeAppConfig applied_settings;
    unsigned int overlay_toggle_requests;
    PoeWindowEventHandler event_handler;
    void *event_handler_data;
} PoeWindow;

int poe_window_create(PoeWindow *window, const wchar_t *title, const PoeAppConfig *config);
void poe_window_events(PoeWindow *window);
void poe_window_destroy(PoeWindow *window);
void poe_window_set_event_handler(PoeWindow *window, PoeWindowEventHandler handler, void *user_data);
void poe_window_apply_settings(PoeWindow *window, const PoeAppConfig *config);
void poe_window_show(PoeWindow *window);
void poe_window_hide(PoeWindow *window);
int poe_window_hotkeys_have_errors(const PoeWindow *window);
void poe_window_set_hotkey_capture_mode(PoeWindow *window, int active);
int poe_window_take_overlay_toggle_request(PoeWindow *window);
float poe_window_get_scale(const PoeWindow *window);

#endif
