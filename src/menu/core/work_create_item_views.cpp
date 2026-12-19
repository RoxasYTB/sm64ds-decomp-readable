#include "menu/core/menu_work.h"
#include "menu/item/item_viewer.h"
#include "menu/core/menu.h"

void work_create_item_views(void) {
    int i;
    for (i = 0; i < MENU_ITEM_VIEW_COUNT; i++) {
        g_menu_work->item_views[i] = Ov007ItemView::create(i);
    }
}
