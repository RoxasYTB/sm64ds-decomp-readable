#include "Ov007SpriteGroup.h"
#include "Ov007MenuMem.h"

extern "C" void OamNode_Destroy(Ov007OamNode *node);

void SpriteItem_Destroy(Ov007SpriteItem *item) {
    OamNode_Destroy(item->node);
    MenuMem_Free(item);
}
