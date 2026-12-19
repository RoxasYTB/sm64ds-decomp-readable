#include "menu/core/menu_display.h"
#include "nitro/gx/gx_vram_load.h"
#include "menu/core/menu.h"

void Ov007Display::copy_oam_buffers() {
    GX_LoadOAM(oam_main, 0, MENU_OAM_BYTES);
    GXS_LoadOAM(oam_sub, 0, MENU_OAM_BYTES);
}
