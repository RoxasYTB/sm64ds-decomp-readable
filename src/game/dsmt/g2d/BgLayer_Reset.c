#include "Ov007BgLayer.h"
#include "Ov007MenuMem.h"

extern void BgLayer_Reset(Ov007BgLayer *layer);

Ov007BgLayer *BgLayer_Create(void *screen, int bg, int priority, u16 width, u16 height) {
    Ov007BgLayer *layer = MenuMem_Alloc(0, sizeof(Ov007BgLayer));
    BgLayer_Reset(layer);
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

void BgLayer_Reset(Ov007BgLayer *layer) {
    layer->fineScrollX = layer->fineScrollY = 0;
    layer->scrollX = layer->scrollY = 0;
    layer->bg = -1;
    layer->visible = 1;
    layer->screen = 0;
    layer->source = 0;
    layer->width = layer->height = 0;
    layer->screenOffset = 0;
    layer->next = layer->prev = 0;
    layer->dirty = 1;
}
