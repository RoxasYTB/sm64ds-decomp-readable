#include "Ov007OamNode.h"
#include "Ov007MenuMem.h"
#include "dsmt/g2d.h"

void Ov007OamNode::Destroy() {
    if (animCount) {
        MenuMem_Free(anims);
    }
    MenuMem_Free(this);
}
