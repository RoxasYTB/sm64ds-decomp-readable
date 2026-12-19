//cpp
/* 3D engine setup and the view matrix.
 * Initialise3dGraphics brings the geometry engine up (display control,
 * clear colour, viewport, the default perspective), Initialise3dGraphicsAndView adds the
 * texture banks and an identity view, ResetMatrixStacks resets the matrix
 * stacks, and CopyToViewMat installs a camera matrix as the view.
 *
 * mwccarm emits .text in reverse source order, so the file reads from the
 * top of the run down.
 *
 * leftovers:
 * - gViewMtx is the view matrix and gInvViewMtx its inverse; neither
 *   is claimed here.
 */
#include "common.h"
#include "nitro/gx/gx_vramcnt.h"
#include "nitro/gx/g3x.h"
#include "nitro/hw/registers.h"
#include "nitro/gx/g3imm_cmd.h"
#include "math/MtxStack.h"

extern Matrix4x3 gViewMtx;    /* the view matrix */
extern Matrix4x3 gInvViewMtx; /* its inverse */
void InitialiseRenderState(void);

#include "nitro/gx/g3_util.h"

// Bring up the geometry engine with the game's default 3D state.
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

// Full 3D setup: engine state, texture banks, an identity view.
void Initialise3dGraphicsAndView(void) {
    Initialise3dGraphics(0);
    GX_SetBankForTex(GX_VRAM_TEX_01_AB);
    GX_SetBankForTexPltt(GX_VRAM_TEXPLTT_01234_EF);
    InitialiseRenderState();
    gViewMtx = IDENTITY_MATRIX4X3;
    MTX_Inverse43(&gViewMtx, &gInvViewMtx);
}

// Reset the matrix stacks: identity texture matrix, then back to
// position-vector mode.
void ResetMatrixStacks(void) {
    G3X_Reset();
    G3_MtxMode(GX_MTXMODE_TEXTURE);
    G3_Identity();
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
}

// Copy the camera matrix into the live view, then invert it.
void CopyToViewMat(const Matrix4x3 *src) {
    gViewMtx = *src;
    MTX_Inverse43(&gViewMtx, &gInvViewMtx);
}

/* OS_Terminate-screen and title font. 0x2000 bytes; the tail is zero. */
extern u8 gDebugFontChars[0x2000];
