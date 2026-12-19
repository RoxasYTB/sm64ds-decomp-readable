#include "Ov007OamNode.h"
#include "Ov007MenuMem.h"
#include "dsmt/g2d.h"

Ov007OamNode *Ov007OamNode::Create(int n) {
    Ov007OamNode *node = (Ov007OamNode *)MenuMem_Alloc(0, sizeof(Ov007OamNode));
    if (n == 0) {
        node->anims = 0;
    } else {
        node->anims = (Ov007CellAnim **)MenuMem_Alloc(0, n * sizeof(Ov007CellAnim *));
    }
    node->Reset();
    node->animCount = n;
    Sprite_SetAnimation(node, 0, 1, 0, 0);
    return node;
}
