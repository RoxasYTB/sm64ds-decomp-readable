#include "menu/gfx2d/oam_node.h"
#include "menu/gfx2d/gfx2d.h"

void MenuOamList::append(MenuOamNode* node)
{
    if (head == 0) {
        tail = node;
        head = tail;
    } else {
        node->prev = tail;
        tail->next = node;
        tail = node;
    }
}
