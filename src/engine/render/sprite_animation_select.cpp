#include "menu/gfx2d/oam_node.h"
#include "menu/gfx2d/gfx2d.h"

void Sprite_SetAnimation(Ov007OamNode *node, int animIndex, int mode, int rev, int frame) {
    node->animIndex = animIndex;
    if (frame >= 0) {
        node->frame = frame;
        node->tick = 0;
    }
    node->mode = mode;
    node->rev = rev;
}
