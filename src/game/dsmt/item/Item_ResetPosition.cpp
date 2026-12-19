#include "Ov007Item.h"
#include "dsmt/item.h"

void Ov007Item::ResetPosition() {
    posX = layout->homeX << 12;
    posY = layout->homeY << 12;
}
