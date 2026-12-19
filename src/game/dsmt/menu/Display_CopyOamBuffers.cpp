#include "Ov007Display.h"
#include "nitro/gx/gx_load.h"
#include "dsmt/menu.h"

void Ov007Display::CopyOamBuffers() {
    GX_LoadOAM(oamMain, 0, MENU_OAM_BYTES);
    GXS_LoadOAM(oamSub, 0, MENU_OAM_BYTES);
}
