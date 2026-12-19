#ifndef POE_RENDERER_INTERNAL_H
#define POE_RENDERER_INTERNAL_H

#include <windows.h>

#include "renderer/renderer.h"

struct PoeRenderer {
    void *state;
    PoeWindow *window;
    void *ui_context;
    void *ui_view;
    void (*destroy)(void *state);
    void (*input_begin)(void *state);
    void (*input_end)(void *state);
    int (*present)(void *state);
    int (*handle_event)(
        void *state,
        HWND hwnd,
        UINT message,
        WPARAM wparam,
        LPARAM lparam);
};

#endif
