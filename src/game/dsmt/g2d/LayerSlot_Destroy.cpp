#include "Ov007BgLayer.h"
#include "Ov007LayerSlot.h"
#include "Ov007MenuMem.h"
#include "dsmt/g2d.h"
#include "dsmt/menu.h"

void Ov007LayerSlot::Destroy() {
    unsigned char kind = this->kind;
    if (kind == LAYER_SLOT_MAIN_FOLLOW || kind == LAYER_SLOT_FILE_BACKDROP)
        MenuMem_Free(layer->screen);
    MenuState_Free(state);
    MenuMem_Free(this);
}
