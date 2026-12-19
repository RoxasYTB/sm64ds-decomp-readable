#include "menu/gfx2d/bg_layer.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

Ov007BgLayer *BgLayer_Create(void *screen, int bg, int priority, u16 width, u16 height) {
    Ov007BgLayer *layer = (Ov007BgLayer *)MenuMem_Alloc(0, sizeof(Ov007BgLayer));
    layer->Reset();
    layer->screen = screen;
    layer->width = width;
    layer->height = height;
    layer->bg = bg;
    layer->priority = priority;
    return layer;
}

#pragma long_calls on
void BgLayer_Free(void *block) {
    MenuMem_Free(block);
}
#pragma long_calls off

void Ov007BgLayer::Reset() {
    fineScrollX = fineScrollY = 0;
    scrollX = scrollY = 0;
    bg = -1;
    visible = 1;
    screen = 0;
    source = 0;
    width = height = 0;
    screenOffset = 0;
    next = prev = 0;
    dirty = 1;
}
