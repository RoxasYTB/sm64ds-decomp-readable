//cpp
#include "types.h"
#include "nitro/gx/g3x.h"
#include "nitro/gx/g3imm_cmd.h"

/* 3D engine setup: anti-aliasing, alpha blending, toon shading, W-buffered
 * auto-sorted swaps and the clear colour. */
void Menu_Init3DEngine(void) {
    G3X_AntiAlias(true);
    G3X_AlphaBlend(true);
    G3X_SetShading(GX_SHADING_TOON);
    G3_SwapBuffers(GX_SORTMODE_AUTO, GX_BUFFERMODE_W);
    G3X_SetClearColor(0, 0, GX_RGB(31, 31, 31), GX_RGB(31, 1, 0), 0);
}
