#include "renderer/renderer_internal.h"

#include <stdlib.h>
#include <stdio.h>

#include "platform/windows/window.h"
#include "ui/price_check_view.h"

#ifdef POE_HAS_D3D12
int poe_d3d12_create(PoeRenderer *renderer, PoeWindow *window);
#endif

static int poe_renderer_handle_window_event(void *user_data, HWND hwnd,
    UINT message, WPARAM wparam, LPARAM lparam)
{
    PoeRenderer *renderer = (PoeRenderer *)user_data;
    if (renderer == NULL || renderer->handle_event == NULL) return 0;
    return renderer->handle_event(renderer->state, hwnd, message, wparam, lparam);
}

static void poe_renderer_hotkey_capture_changed(void *user_data, int active)
{
    PoeRenderer *renderer = (PoeRenderer *)user_data;
    if (renderer != NULL && renderer->window != NULL) {
        poe_window_set_hotkey_capture_mode(renderer->window, active);
        if (!active && renderer->application != NULL) {
            poe_window_apply_settings(renderer->window, &renderer->application->settings);
            if (poe_window_hotkeys_have_errors(renderer->window))
                (void)snprintf(renderer->application->status, sizeof(renderer->application->status),
                    "One or more global shortcuts could not be registered. They may be used by another application.");
        }
    }
}

static int poe_renderer_create_d3d12(PoeRenderer *renderer, PoeWindow *window)
{
#ifdef POE_HAS_D3D12
    return poe_d3d12_create(renderer, window);
#else
    (void)renderer;
    (void)window;
    return 0;
#endif
}

int poe_renderer_create(PoeRenderer **out_renderer, PoeRendererBackend backend,
    PoeWindow *window, PoeApplicationState *application)
{
    PoeRenderer *renderer;
    if (out_renderer == NULL || window == NULL || window->hwnd == NULL || application == NULL)
        return 0;
    *out_renderer = NULL;
    if (backend != POE_BACKEND_AUTO && backend != POE_BACKEND_D3D12) return 0;

    renderer = (PoeRenderer *)calloc(1, sizeof(*renderer));
    if (renderer == NULL) return 0;
    renderer->application = application;

    if (!poe_renderer_create_d3d12(renderer, window)) {
        free(renderer);
        return 0;
    }

    renderer->window = window;
    poe_price_check_view_set_hotkey_capture_callback((PoePriceCheckView *)renderer->ui_view,
        poe_renderer_hotkey_capture_changed, renderer);
    poe_window_configure_clipboard((struct nk_context *)renderer->ui_context);
    poe_price_check_view_set_application((PoePriceCheckView *)renderer->ui_view, application);
    poe_price_check_view_set_paste_callback((PoePriceCheckView *)renderer->ui_view,
        poe_window_read_clipboard_utf8, NULL);
    poe_window_set_event_handler(window, poe_renderer_handle_window_event, renderer);
    *out_renderer = renderer;
    return 1;
}

void poe_renderer_input_begin(PoeRenderer *renderer)
{
    if (renderer != NULL && renderer->input_begin != NULL) renderer->input_begin(renderer->state);
}

void poe_renderer_input_end(PoeRenderer *renderer)
{
    if (renderer != NULL && renderer->input_end != NULL) renderer->input_end(renderer->state);
}

int poe_renderer_present(PoeRenderer *renderer)
{
    return renderer != NULL && renderer->present != NULL ? renderer->present(renderer->state) : 0;
}

void poe_renderer_destroy(PoeRenderer *renderer)
{
    if (renderer == NULL) return;
    if (renderer->window != NULL) poe_window_set_event_handler(renderer->window, NULL, NULL);
    if (renderer->destroy != NULL) renderer->destroy(renderer->state);
    free(renderer);
}
