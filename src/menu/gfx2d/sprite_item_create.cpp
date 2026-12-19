#include "menu/gfx2d/sprite_group.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

Ov007SpriteItem *Ov007SpriteItem::create(int anim_count) {
    Ov007SpriteItem *item = (Ov007SpriteItem *)menu_mem_alloc(0, sizeof(Ov007SpriteItem));
    item->node = Ov007OamNode::create(anim_count);
    item->half6 = 0;
    item->half4 = item->half6;
    item->margin = 0;
    item->Reset();
    return item;
}
