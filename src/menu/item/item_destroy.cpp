#include "menu/item/item_state.h"
#include "menu/core/menu_memory.h"
#include "menu/item/menu_item.h"
#include "menu/core/menu.h"

void Ov007Item::destroy()
{
    menu_state_free(state);
    menu_mem_free(this);
}
