#include "menu/item/item_state.h"
#include "menu/item/menu_item.h"

void Ov007Item::reset_position()
{
    pos_x = layout->home_x << 12;
    pos_y = layout->home_y << 12;
}
