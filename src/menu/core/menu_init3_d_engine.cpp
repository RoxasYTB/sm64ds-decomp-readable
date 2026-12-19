#include "base_types.h"
#include "nitro/gx/gx_3d_engine.h"
#include "nitro/gx/gx_3d_immediate_commands.h"
#include "menu/core/menu.h"

void menu_init3_d_engine(void) {
    G3X_AntiAlias(true);
    G3X_AlphaBlend(true);
    G3X_SetShading(GX_SHADING_TOON);
    G3_SwapBuffers(GX_SORTMODE_AUTO, GX_BUFFERMODE_W);
    G3X_SetClearColor(0, 0, GX_RGB(31, 31, 31), GX_RGB(31, 1, 0), 0);
}
