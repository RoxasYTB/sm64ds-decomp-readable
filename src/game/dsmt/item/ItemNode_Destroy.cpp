#include "Ov007OamNode.h"
#include "Ov007Item.h"
#include "Ov007MenuMem.h"
#include "dsmt/g2d.h"
#include "dsmt/item.h"

void Ov007ItemNode::Destroy() {
    if (item->id == 0)
        node->head->Destroy();
    item->Destroy();
    node->Destroy();
    MenuMem_Free(this);
}
