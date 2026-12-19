#ifndef POE_RENDERER_INTERNAL_H
#define POE_RENDERER_INTERNAL_H

#include "renderer/renderer.h"

struct PoeRenderer {
    void *state;
    void (*destroy)(void *state);
    void (*input_begin)(void *state);
    void (*input_end)(void *state);
    int (*present)(void *state);
};

#endif
