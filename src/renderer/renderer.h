#ifndef POE_RENDERER_H
#define POE_RENDERER_H

#include "core/config.h"

typedef struct PoeWindow PoeWindow;
typedef struct PoeRenderer PoeRenderer;
typedef struct PoeApplicationState PoeApplicationState;

int poe_renderer_create(
    PoeRenderer **out_renderer,
    PoeRendererBackend backend,
    PoeWindow *window,
    PoeApplicationState *application);

void poe_renderer_input_begin(PoeRenderer *renderer);
void poe_renderer_input_end(PoeRenderer *renderer);
int poe_renderer_present(PoeRenderer *renderer);
void poe_renderer_destroy(PoeRenderer *renderer);

#endif
