#include "menu/gfx2d/oam_node.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

MenuOamList* MenuOamList::create(void)
{
    MenuOamList* list = (MenuOamList*)menu_mem_alloc(0, sizeof(MenuOamList));
    list->clear();
    return list;
}

#pragma long_calls on
void oam_list_free(void* block)
{
    menu_mem_free(block);
}
#pragma long_calls off

void MenuOamList::clear()
{
    tail = 0;
    head = tail;
}
