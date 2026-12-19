#include "nitro/gx/gx_saved_state.h"
#include "nitro/hw/io_registers.h"

void GX_InitGXState(void)
{
    g_gx_state.lcdc = 0;
    g_gx_state.bg = 0;
    g_gx_state.obj = 0;
    g_gx_state.arm7 = 0;
    g_gx_state.tex = 0;
    g_gx_state.texPltt = 0;
    g_gx_state.clrImg = 0;
    g_gx_state.bg_ext_pltt = 0;
    g_gx_state.objExtPltt = 0;
    g_gx_state.sub_bg = 0;
    g_gx_state.sub_obj = 0;
    g_gx_state.sub_bgExtPltt = 0;
    g_gx_state.sub_objExtPltt = 0;

    REG_VRAMCNT = 0;
    REG_VRAMCNT_E = 0;
    REG_VRAMCNT_F = 0;
    REG_VRAMCNT_G = 0;
    REG_VRAM_HI_CNT = 0;
}
