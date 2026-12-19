#include "types.h"
#include "Ov007MenuState.h"
#include "Ov007Item.h"
#include "Ov007MenuMem.h"
extern void *MenuState_Create(int initialState);
extern void Item_ResetPosition(Ov007Item *item);

Ov007Item *Item_Create(int id, Ov007ItemLayout *layout, Ov007HitBox *hitBox) {
    Ov007Item *item = MenuMem_Alloc(0, sizeof(Ov007Item));
    item->state = MenuState_Create(1);
    item->id = id;
    item->half02 = 0;
    item->layout = layout;
    item->hitBox = hitBox;
    item->posY = 0;
    item->posX = item->posY;
    item->visible = 1;
    item->fade = FX32_CONST(1.0);
    item->slideOut = FX32_CONST(1.0);
    item->wiggleTimer = 0;
    Item_ResetPosition(item);
    return item;
}
