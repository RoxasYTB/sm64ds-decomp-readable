#include "menu/gfx2d/oam_node.h"
#include "nitro/gx/gx_shared.h"
#include "menu/gfx2d/gfx2d.h"

int OamList_Draw(Ov007OamList *list, GXOamAttr *oam, int slot) {
    Ov007OamNode *head = list->head;
    if (head == 0)
        return 0;
    return OamNode_Draw(oam, head, 0, 0, 1, OAM_PRIORITY_NONE, 0, slot);
}
