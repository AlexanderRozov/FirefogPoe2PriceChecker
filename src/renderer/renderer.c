#include "renderer/renderer_internal.h"
#include <stdlib.h>

#ifdef POE_HAS_D3D12
int poe_d3d12_create(PoeRenderer *renderer, PoeWindow *window);
#endif

int poe_renderer_create(PoeRenderer **out_renderer, PoeRendererBackend backend, PoeWindow *window)
{
    PoeRenderer *renderer;

    if (out_renderer == NULL || window == NULL || window->hwnd == NULL) {
        return 0;
    }

    *out_renderer = NULL;

    if (backend == POE_BACKEND_VULKAN) {
        return 0;
    }

    renderer = (PoeRenderer *)calloc(1, sizeof(*renderer));
    if (renderer == NULL) {
        return 0;
    }

    if (backend == POE_BACKEND_AUTO || backend == POE_BACKEND_D3D12) {
#ifdef POE_HAS_D3D12
        if (poe_d3d12_create(renderer, window)) {
            *out_renderer = renderer;
            return 1;
        }
#endif
    }

    free(renderer);
    return 0;
}

int poe_renderer_present(PoeRenderer *renderer)
{
    if (renderer == NULL || renderer->present == NULL) {
        return 0;
    }

    return renderer->present(renderer->state);
}

void poe_renderer_destroy(PoeRenderer *renderer)
{
    if (renderer == NULL) {
        return;
    }

    if (renderer->destroy != NULL) {
        renderer->destroy(renderer->state);
    }

    free(renderer);
}
