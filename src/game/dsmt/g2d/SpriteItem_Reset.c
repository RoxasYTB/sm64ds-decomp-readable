#include "Ov007SpriteGroup.h"

void SpriteItem_Reset(Ov007SpriteItem *item) {
    item->half8 = -1;
    item->half6 = 0;
    item->half4 = item->half6;
    item->node->visible = 0;
}
