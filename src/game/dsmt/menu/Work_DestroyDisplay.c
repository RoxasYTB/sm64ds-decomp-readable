#include "Ov007Work.h"

extern void ItemNode_Destroy(struct Ov007ItemNode *node);
extern void LayerSlot_Destroy(void *slot);
extern void Display_Destroy(struct Ov007Display *display);

/* Frees the nine item nodes, the eight layer slots and the display record. */
void Work_DestroyDisplay(void) {
    int i;
    for (i = 0; i < MENU_ITEM_NODE_COUNT; i++) {
        ItemNode_Destroy(gMenuWork->itemNodes[i]);
    }
    for (i = 0; i < MENU_LAYER_SLOT_COUNT; i++) {
        LayerSlot_Destroy(gMenuWork->layerSlots[i]);
    }
    Display_Destroy(gMenuWork->display);
}
