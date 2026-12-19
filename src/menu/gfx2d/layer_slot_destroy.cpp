#include "menu/gfx2d/bg_layer.h"
#include "menu/gfx2d/layer_slot.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/core/menu.h"

void Ov007LayerSlot::Destroy() {
    unsigned char kind = this->kind;
    if (kind == LAYER_SLOT_MAIN_FOLLOW || kind == LAYER_SLOT_FILE_BACKDROP)
        MenuMem_Free(layer->screen);
    MenuState_Free(state);
    MenuMem_Free(this);
}
