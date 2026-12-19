#include "menu/gfx2d/bg_layer.h"
#include "menu/gfx2d/gfx2d.h"

void MenuBgList::append(MenuBgLayer* layer)
{
    if (head == 0) {
        tail = layer;
        head = tail;
    } else {
        layer->prev = tail;
        tail->next = layer;
        tail = layer;
    }
}
