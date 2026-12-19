#include "Ov007BgLayer.h"
#include "Ov007LayerSlot.h"
#include "Ov007MenuMem.h"

extern void MenuState_Free(void *state);

void LayerSlot_Destroy(Ov007LayerSlot *slot) {
    unsigned char kind = slot->kind;
    if (kind == LAYER_SLOT_MAIN_FOLLOW || kind == LAYER_SLOT_FILE_BACKDROP)
        MenuMem_Free(slot->layer->screen);
    MenuState_Free(slot->state);
    MenuMem_Free(slot);
}
