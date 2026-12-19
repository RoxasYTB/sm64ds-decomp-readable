#include "menu/item/item_state.h"
#include "menu/item/menu_item.h"

void Ov007Item::ResetPosition() {
    posX = layout->homeX << 12;
    posY = layout->homeY << 12;
}
