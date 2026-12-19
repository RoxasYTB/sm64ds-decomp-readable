#include "menu/item/item_state.h"
#include "menu/item/menu_item.h"

void Ov007Item::set_slide_position(int t)
{
    Ov007ItemLayout* layout = this->layout;
    int dx = layout->slide_x << 12;
    if (t < FX32_CONST(1.0)) {
        if (t <= 0)
            dx = 0;
        else
            dx = (int)(((s64)t * dx) >> 12);
    }
    int dy = layout->slide_y << 12;
    if (t < FX32_CONST(1.0)) {
        if (t <= 0)
            dy = 0;
        else
            dy = (int)(((s64)t * dy) >> 12);
    }
    pos_x = dx + (layout->home_x << 12);
    pos_y = dy + (layout->home_y << 12);
}
