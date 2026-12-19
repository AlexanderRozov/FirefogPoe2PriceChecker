#ifndef POE_RENDERER_H
#define POE_RENDERER_H
#include "core/config.h"
#include "platform/windows/window.h"

typedef struct PoeRenderer PoeRenderer;

int poe_renderer_create(PoeRenderer **out_renderer, PoeRendererBackend backend, PoeWindow *window);
int poe_renderer_present(PoeRenderer *renderer);
void poe_renderer_destroy(PoeRenderer *renderer);

#endif
