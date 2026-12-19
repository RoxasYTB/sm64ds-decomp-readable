#include "game/game_common.h"
#include "nitro/gx/gx_vram_banks.h"
#include "nitro/gx/gx_3d_engine.h"
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_3d_immediate_commands.h"
#include "engine/math/matrix_stack.h"

extern Matrix4x3 gViewMtx;
extern Matrix4x3 gInvViewMtx;
void InitialiseRenderState(void);

#include "nitro/gx/gx_3d_util.h"

extern "C" void Initialise3dGraphics(int arg) {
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

void Initialise3dGraphicsAndView(void) {
    Initialise3dGraphics(0);
    GX_SetBankForTex(GX_VRAM_TEX_01_AB);
    GX_SetBankForTexPltt(GX_VRAM_TEXPLTT_01234_EF);
    InitialiseRenderState();
    gViewMtx = IDENTITY_MATRIX4X3;
    MTX_Inverse43(&gViewMtx, &gInvViewMtx);
}

void ResetMatrixStacks(void) {
    G3X_Reset();
    G3_MtxMode(GX_MTXMODE_TEXTURE);
    G3_Identity();
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
}

void CopyToViewMat(const Matrix4x3 *src) {
    gViewMtx = *src;
    MTX_Inverse43(&gViewMtx, &gInvViewMtx);
}

extern u8 gDebugFontChars[0x2000];
