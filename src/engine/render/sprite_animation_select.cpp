#include "menu/gfx2d/oam_node.h"
#include "menu/gfx2d/gfx2d.h"

void sprite_set_animation(Ov007OamNode *node, int anim_index, int mode, int rev, int frame) {
    node->anim_index = anim_index;
    if (frame >= 0) {
        node->frame = frame;
        node->tick = 0;
    }
    node->mode = mode;
    node->rev = rev;
}
