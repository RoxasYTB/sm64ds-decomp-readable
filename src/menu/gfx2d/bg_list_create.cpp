#include "menu/gfx2d/bg_layer.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

MenuBgList* MenuBgList::create(int engines, int mask)
{
    MenuBgList* list = (MenuBgList*)menu_mem_alloc(0, sizeof(MenuBgList));
    list->clear();
    list->engines = engines;
    list->mask = mask;
    return list;
}
