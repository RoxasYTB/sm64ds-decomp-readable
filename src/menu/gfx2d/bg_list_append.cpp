#include "menu/gfx2d/bg_layer.h"
#include "menu/gfx2d/gfx2d.h"

void Ov007BgList::append(Ov007BgLayer *layer) {
    if (head == 0) {
        tail = layer;
        head = tail;
    } else {
        layer->prev = tail;
        tail->next = layer;
        tail = layer;
    }
}
