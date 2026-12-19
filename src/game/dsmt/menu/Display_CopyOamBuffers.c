#include "Ov007Display.h"
#include "nitro/gx/gx_load.h"

/* Copies the display's two OAM buffers (128 entries each) into the main
 * and sub engines' OAM. */
void Display_CopyOamBuffers(Ov007Display *display) {
    GX_LoadOAM(display->oamMain, 0, MENU_OAM_BYTES);
    GXS_LoadOAM(display->oamSub, 0, MENU_OAM_BYTES);
}
