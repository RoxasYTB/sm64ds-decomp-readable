#include "base_types.h"
#include "menu/core/menu_state.h"
#include "menu/item/item_state.h"
#include "menu/core/menu_memory.h"
#include "menu/item/menu_item.h"
#include "menu/core/menu.h"

Ov007Item* Ov007Item::create(int id, Ov007ItemLayout* layout, Ov007HitBox* hit_box)
{
    Ov007Item* item = (Ov007Item*)menu_mem_alloc(0, sizeof(Ov007Item));
    item->state = Ov007MenuState::create(1);
    item->id = id;
    item->half02 = 0;
    item->layout = layout;
    item->hit_box = hit_box;
    item->pos_y = 0;
    item->pos_x = item->pos_y;
    item->visible = 1;
    item->fade = FX32_CONST(1.0);
    item->slide_out = FX32_CONST(1.0);
    item->wiggle_timer = 0;
    item->reset_position();
    return item;
}
