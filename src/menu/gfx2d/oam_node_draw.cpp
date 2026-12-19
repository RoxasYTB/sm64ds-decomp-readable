#include "menu/gfx2d/oam_node.h"
#include "nitro/gx/gx_shared.h"
#include "menu/gfx2d/gfx2d.h"

int oam_node_draw(
        GXOamAttr* oam,
        Ov007OamNode* node,
        int x,
        int y,
        int shown_in,
        unsigned char priority_in,
        int mosaic_in,
        int slot
)
{
    int shown, mosaic, screen_x, screen_y;
    unsigned char priority = priority_in;

    screen_x = node->x + x;
    screen_y = node->y + y;

    if (priority > OAM_PRIORITY_MAX)
        priority = node->priority;

    if (node->mosaic != 0 || mosaic_in != 0)
        mosaic = 1;
    else
        mosaic = 0;

    if (node->visible != 0 && shown_in != 0)
        shown = 1;
    else
        shown = 0;

    if (shown) {
        if (node->anim_count) {
            Ov007CellAnim* anim = node->anims[node->anim_index];
            if (anim) {
                int i;
                Ov007Cell* cell = anim->frames[node->frame];
                for (i = 0; i < cell->count; i++) {
                    oam_write_cell_entry(
                            &oam[slot],
                            &cell->oam[i],
                            (screen_x >> 12) + anim->offset_x,
                            (screen_y >> 12) + anim->offset_y,
                            priority,
                            node->flip,
                            mosaic,
                            node->affine_index
                    );
                    slot++;
                }
                node->step_anim(anim);
            }
        }
    }

    if (node->next)
        slot = oam_node_draw(oam, node->next, x, y, shown_in, priority_in, mosaic_in, slot);
    if (node->head)
        slot = oam_node_draw(oam, node->head, screen_x, screen_y, shown, priority, mosaic, slot);

    return slot;
}
