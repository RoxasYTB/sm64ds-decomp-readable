#include "Ov007OamNode.h"
#include "Ov007MenuMem.h"

extern "C" {
void OamNode_Destroy(Ov007OamNode *node) {
    if (node->animCount) {
        MenuMem_Free(node->anims);
    }
    MenuMem_Free(node);
}
}
