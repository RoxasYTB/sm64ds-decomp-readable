#include "Ov007SpriteGroup.h"
#include "Ov007MenuMem.h"

extern void SpriteItem_Destroy(Ov007SpriteItem *item);
extern "C" void OamNode_Destroy(Ov007OamNode *node);

void SpriteGroup_Destroy(Ov007SpriteGroup *grp) {
    int i;
    for (i = 0; i < *grp->layout; i++) {
        SpriteItem_Destroy(grp->items[i]);
    }
    MenuMem_Free(grp->items);
    OamNode_Destroy(grp->root);
    SpriteItem_Destroy(grp->extra);
    MenuMem_Free(grp);
}
