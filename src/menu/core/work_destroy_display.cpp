#include "menu/core/menu_work.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/item/menu_item.h"
#include "menu/core/menu.h"

void work_destroy_display(void)
{
    int i;
    for (i = 0; i < MENU_ITEM_NODE_COUNT; i++) {
        g_menu_work->item_nodes[i]->destroy();
    }
    for (i = 0; i < MENU_LAYER_SLOT_COUNT; i++) {
        g_menu_work->layer_slots[i]->destroy();
    }
    g_menu_work->display->destroy();
}
