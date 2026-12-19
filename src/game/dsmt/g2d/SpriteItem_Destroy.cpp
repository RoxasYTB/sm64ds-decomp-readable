#include "Ov007SpriteGroup.h"
#include "Ov007MenuMem.h"
#include "dsmt/g2d.h"

void Ov007SpriteItem::Destroy() {
    node->Destroy();
    MenuMem_Free(this);
}
