#include "menu/core/menu_display.h"
#include "nitro/gx/gx_vram_load.h"
#include "menu/core/menu.h"

void Ov007Display::CopyOamBuffers() {
    GX_LoadOAM(oamMain, 0, MENU_OAM_BYTES);
    GXS_LoadOAM(oamSub, 0, MENU_OAM_BYTES);
}
