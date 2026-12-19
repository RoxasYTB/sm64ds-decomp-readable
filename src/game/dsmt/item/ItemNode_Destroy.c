#include "Ov007OamNode.h"
#include "Ov007Item.h"
#include "Ov007MenuMem.h"

extern void OamNode_Destroy(Ov007OamNode *node);
extern void Item_Destroy(Ov007Item *item);

void ItemNode_Destroy(Ov007ItemNode *in) {
    if (in->item->id == 0)
        OamNode_Destroy(in->node->head);
    Item_Destroy(in->item);
    OamNode_Destroy(in->node);
    MenuMem_Free(in);
}
