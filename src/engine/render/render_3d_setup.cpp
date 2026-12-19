#include "game/game_common.h"
#include "nitro/gx/gx_vram_banks.h"
#include "nitro/gx/gx_3d_engine.h"
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_3d_immediate_commands.h"
#include "engine/math/matrix_stack.h"

extern Matrix4x3 g_view_mtx;
extern Matrix4x3 g_inv_view_mtx;
void initialise_render_state(void);

#include "nitro/gx/gx_3d_util.h"

extern "C" void initialise3_d_graphics(int arg)
{
    G3X_Init();
    G3X_InitTable();
    G3X_InitMtxStack();
    G3X_SetShading(GX_SHADING_TOON);
    G3X_AntiAlias(true);
    G3X_AlphaBlend(true);
    G3X_EdgeMarking(false);
    G3X_SetClearColor(0, arg, 0x7fff, 0x3f, false);
    G3_ViewPort(0, 0, 255, 191);
    G3i_PerspectiveW_(FX32_CONST(0.342), 0xf09, 0x1555, FX32_ONE, FX32_CONST(1000), FX32_ONE, 1, 0);
    G3_StoreMtx(0);
    G3_SwapBuffers(GX_SORTMODE_MANUAL, GX_BUFFERMODE_W);
}

void initialise3_d_graphics_and_view(void)
{
    initialise3_d_graphics(0);
    GX_SetBankForTex(GX_VRAM_TEX_01_AB);
    GX_SetBankForTexPltt(GX_VRAM_TEXPLTT_01234_EF);
    initialise_render_state();
    g_view_mtx = g_identity_matrix4x3;
    MTX_Inverse43(&g_view_mtx, &g_inv_view_mtx);
}

void reset_matrix_stacks(void)
{
    G3X_Reset();
    G3_MtxMode(GX_MTXMODE_TEXTURE);
    G3_Identity();
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
}

void copy_to_view_mat(const Matrix4x3* src)
{
    g_view_mtx = *src;
    MTX_Inverse43(&g_view_mtx, &g_inv_view_mtx);
}

extern u8 g_debug_font_chars[0x2000];
