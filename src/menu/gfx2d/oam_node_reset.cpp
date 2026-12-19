#include "menu/gfx2d/oam_node.h"
#include "menu/gfx2d/gfx2d.h"

void Ov007OamNode::reset()
{
    int i;
    y = 0;
    x = y;
    visible = 1;
    flip = 0;
    priority = 0;
    mosaic = 0;
    affine_index = -1;
    anim_count = 0;
    anim_index = 0;
    mode = 0;
    rev = 0;
    paused = 0;
    frame = 0;
    tick = 0;
    changed = 0;
    prev = 0;
    next = prev;
    head = next;
    owner = head;
    for (i = 0; i < anim_count; i++) {
        anims[i] = 0;
    }
}
