#include "base_types.h"
#include "menu/gfx2d/sprite_group.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx3d/menu_camera.h"
#include "menu/gfx2d/gfx2d.h"

void Ov007SpriteItem::CullOffscreen() {
    s32 y;
    s32 margin;
    s32 x;
    s32 inside;
    s32 insideX;
    s32 negM;
    Ov007OamNode *node;
    s32 visible;

    node = this->node;
    margin = this->margin;
    x = node->x >> 12;
    inside = 0;
    insideX = 0;
    negM = -margin;
    y = node->y >> 12;

    if (negM <= x && x <= margin + SCREEN_WIDTH - 1)
        insideX = 1;
    if (insideX && negM <= y && y <= margin + SCREEN_HEIGHT - 1)
        inside = 1;

    visible = node->visible;
    if ((visible == 0 && inside) || (visible != 0 && !inside))
        node->visible = (visible == 0);
}

Ov007SpriteGroup *Ov007SpriteGroup::Create(int *layout, int extraAnims) {
    Ov007SpriteGroup *grp = (Ov007SpriteGroup *)MenuMem_Alloc(0, sizeof(Ov007SpriteGroup));
    grp->layout = layout;
    grp->root = Ov007OamNode::Create(0);
    grp->root->priority = OAM_PRIORITY_NONE;
    grp->root->visible = 0;
    grp->extra = Ov007SpriteItem::Create(extraAnims);
    OamNode_AddChild(grp->root, grp->extra->node);
    grp->items = (Ov007SpriteItem **)MenuMem_Alloc(0, *layout << 2);
    int i = 0;
    while (i < *layout) {
        grp->items[i] = Ov007SpriteItem::Create(layout[2]);
        Ov007SpriteItem *item = grp->items[i];
        item->Reset();
        OamNode_AddChild(grp->root, item->node);
        i++;
    }
    grp->word14 = 0;
    grp->word10 = -1;
    return grp;
}
