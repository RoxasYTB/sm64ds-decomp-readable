#include "nitro/gx/gx_saved_state.h"
#include "nitro/hw/io_registers.h"

void GX_InitGXState(void)
{
    gGXState.lcdc = 0;
    gGXState.bg = 0;
    gGXState.obj = 0;
    gGXState.arm7 = 0;
    gGXState.tex = 0;
    gGXState.texPltt = 0;
    gGXState.clrImg = 0;
    gGXState.bgExtPltt = 0;
    gGXState.objExtPltt = 0;
    gGXState.sub_bg = 0;
    gGXState.sub_obj = 0;
    gGXState.sub_bgExtPltt = 0;
    gGXState.sub_objExtPltt = 0;

    REG_VRAMCNT = 0;
    REG_VRAMCNT_E = 0;
    REG_VRAMCNT_F = 0;
    REG_VRAMCNT_G = 0;
    REG_VRAM_HI_CNT = 0;
}
