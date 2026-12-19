#include "menu/gfx2d/oam_node.h"
#include "menu/gfx2d/gfx2d.h"

void oam_node_add_child(Ov007OamNode* parent, Ov007OamNode* child)
{
    child->owner = parent;
    if (parent->head == 0) {
        parent->head = child;
        return;
    }
    parent = parent->head;
    while (parent->next != 0)
        parent = parent->next;
    parent->next = child;
}
