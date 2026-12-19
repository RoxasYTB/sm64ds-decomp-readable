#include "menu/gfx2d/oam_node.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

Ov007OamList *Ov007OamList::create(void) {
    Ov007OamList *list = (Ov007OamList *)menu_mem_alloc(0, sizeof(Ov007OamList));
    list->clear();
    return list;
}

#pragma long_calls on
void oam_list_free(void *block) {
    menu_mem_free(block);
}
#pragma long_calls off

void Ov007OamList::clear() {
    tail = 0;
    head = tail;
}
