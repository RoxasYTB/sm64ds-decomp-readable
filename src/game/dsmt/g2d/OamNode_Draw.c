#include "Ov007OamNode.h"
#include "nitro/gx/gxcommon.h"

extern void Oam_WriteCellEntry(GXOamAttr *dst, const Ov007CellEntry *src, int xoff, int yoff,
                                unsigned char prio, int flip, int mosaic, int affineIdx);
extern void OamNode_StepAnim(Ov007OamNode *node, Ov007CellAnim *anim);
extern int OamNode_Draw(GXOamAttr *oam, Ov007OamNode *node, int x, int y, int shownIn,
                               unsigned char priorityIn, int mosaicIn, int slot);

int OamNode_Draw(GXOamAttr *oam, Ov007OamNode *node, int x, int y, int shownIn,
                        unsigned char priorityIn, int mosaicIn, int slot) {
    int shown, mosaic, screenX, screenY;
    unsigned char priority = priorityIn;

    screenX = node->x + x;
    screenY = node->y + y;

    if (priority > OAM_PRIORITY_MAX)
        priority = node->priority;

    if (node->mosaic != 0 || mosaicIn != 0)
        mosaic = 1;
    else
        mosaic = 0;

    if (node->visible != 0 && shownIn != 0)
        shown = 1;
    else
        shown = 0;

    if (shown) {
        if (node->animCount) {
            Ov007CellAnim *anim = node->anims[node->animIndex];
            if (anim) {
                int i;
                Ov007Cell *cell = anim->frames[node->frame];
                for (i = 0; i < cell->count; i++) {
                    Oam_WriteCellEntry(&oam[slot], &cell->oam[i], (screenX >> 12) + anim->offsetX,
                                        (screenY >> 12) + anim->offsetY, priority, node->flip,
                                        mosaic, node->affineIndex);
                    slot++;
                }
                OamNode_StepAnim(node, anim);
            }
        }
    }

    if (node->next)
        slot = OamNode_Draw(oam, node->next, x, y, shownIn, priorityIn, mosaicIn, slot);
    if (node->head)
        slot =
            OamNode_Draw(oam, node->head, screenX, screenY, shown, priority, mosaic, slot);

    return slot;
}
