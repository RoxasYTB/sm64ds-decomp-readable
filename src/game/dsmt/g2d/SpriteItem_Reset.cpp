#include "Ov007SpriteGroup.h"
#include "dsmt/g2d.h"

void Ov007SpriteItem::Reset() {
    half8 = -1;
    half6 = 0;
    half4 = half6;
    node->visible = 0;
}
