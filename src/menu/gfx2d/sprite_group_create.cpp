#include "base_types.h"
#include "menu/gfx2d/sprite_group.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx3d/menu_camera.h"
#include "menu/gfx2d/gfx2d.h"

void Ov007SpriteItem::cull_offscreen() {
    s32 y;
    s32 margin;
    s32 x;
    s32 inside;
    s32 inside_x;
    s32 neg_m;
    Ov007OamNode *node;
    s32 visible;

    node = this->node;
    margin = this->margin;
    x = node->x >> 12;
    inside = 0;
    inside_x = 0;
    neg_m = -margin;
    y = node->y >> 12;

    if (neg_m <= x && x <= margin + SCREEN_WIDTH - 1)
        inside_x = 1;
    if (inside_x && neg_m <= y && y <= margin + SCREEN_HEIGHT - 1)
        inside = 1;

    visible = node->visible;
    if ((visible == 0 && inside) || (visible != 0 && !inside))
        node->visible = (visible == 0);
}

Ov007SpriteGroup *Ov007SpriteGroup::create(int *layout, int extra_anims) {
    Ov007SpriteGroup *grp = (Ov007SpriteGroup *)menu_mem_alloc(0, sizeof(Ov007SpriteGroup));
    grp->layout = layout;
    grp->root = Ov007OamNode::create(0);
    grp->root->priority = OAM_PRIORITY_NONE;
    grp->root->visible = 0;
    grp->extra = Ov007SpriteItem::create(extra_anims);
    oam_node_add_child(grp->root, grp->extra->node);
    grp->items = (Ov007SpriteItem **)menu_mem_alloc(0, *layout << 2);
    int i = 0;
    while (i < *layout) {
        grp->items[i] = Ov007SpriteItem::create(layout[2]);
        Ov007SpriteItem *item = grp->items[i];
        item->Reset();
        oam_node_add_child(grp->root, item->node);
        i++;
    }
    grp->word14 = 0;
    grp->word10 = -1;
    return grp;
}
