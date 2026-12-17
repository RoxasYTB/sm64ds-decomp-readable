#include "Ov007OamNode.h"
#include "Ov007MenuMem.h"

extern void OamNode_Reset(Ov007OamNode *n);
extern void Sprite_SetAnimation(Ov007OamNode *node, int animIndex, int mode, int rev, int frame);

/* Allocates an OAM node with room for n animations, resets it
 * (OamNode_Reset) and starts animation 0 looping. */
Ov007OamNode *OamNode_Create(int n) {
    Ov007OamNode *node = MenuMem_Alloc(0, sizeof(Ov007OamNode));
    if (n == 0) {
        node->anims = 0;
    } else {
        node->anims = MenuMem_Alloc(0, n * sizeof(Ov007CellAnim *));
    }
    OamNode_Reset(node);
    node->animCount = n;
    Sprite_SetAnimation(node, 0, 1, 0, 0);
    return node;
}
