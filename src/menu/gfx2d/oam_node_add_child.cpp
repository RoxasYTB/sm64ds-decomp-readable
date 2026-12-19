#include "menu/gfx2d/oam_node.h"
#include "menu/gfx2d/gfx2d.h"

void oam_node_add_child(MenuOamNode* parent_entry, MenuOamNode* child_entry)
{
    child_entry->owner = parent_entry;
    if (parent_entry->head == 0) {
        parent_entry->head = child_entry;
        return;
    }
    parent_entry = parent_entry->head;
    while (parent_entry->next != 0)
        parent_entry = parent_entry->next;
    parent_entry->next = child_entry;
}
