#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/item/item_state.h"
#include "menu/item/menu_item.h"

void item_view_request_item_state(int id, int index, short state)
{
    if (id == index)
        return;
    g_menu_work->item_views[index]->item->state->requested_state = state;
}
