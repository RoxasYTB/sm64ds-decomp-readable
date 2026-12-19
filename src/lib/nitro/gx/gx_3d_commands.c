#include "nitro/gx/gx_3d_util.h"
#include "engine/math/matrix_types.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/gx/gx_3d_immediate_commands.h"
#include "engine/math/calc.h"
#include "nitro/hw/io_registers.h"

#define G3I_ROUND_HALF_32 0x80000000LL

static inline void FX_DivAsyncImm(fx32 numer, fx32 denom) {
    reg_CP_DIV_NUMER = (u64)(u32)numer << 32;
    reg_CP_DIV_DENOM = (u32)denom;
}

static inline void FX_InvAsyncImm(fx32 denom) {
    reg_CP_DIV_NUMER = (u64)FX32_ONE << 32;
    reg_CP_DIV_DENOM = (u32)denom;
}

void G3i_PerspectiveW_(fx32 fovySin, fx32 fovyCos, fx32 aspect, fx32 n, fx32 f, fx32 scaleW,
                       int draw, Matrix4x3 *mtxp) {
    MtxFx44 *mtx = (MtxFx44 *)mtxp;
    fx32 fovyCot;
    volatile s32 *port;
    fx32 xScale;
    fx64c invNearMinusFar;
    fx32 zScale;
    fx32 nearFar2;
    fx32 wScale;

    fovyCot = FX_Div(fovyCos, fovySin);
    if (scaleW != FX32_ONE)
        fovyCot = fovyCot * scaleW / FX32_ONE;

    FX_DivAsyncImm(fovyCot, aspect);
    if (draw) {
        reg_G3_MTX_MODE = GX_MTXMODE_PROJECTION;
        port = &reg_G3_MTX_LOAD_4x4;
    }
    if (mtx) {
        mtx->m[0][1] = 0;
        mtx->m[0][2] = 0;
        mtx->m[0][3] = 0;
        mtx->m[1][0] = 0;
        mtx->m[1][2] = 0;
        mtx->m[1][3] = 0;
        mtx->m[2][0] = 0;
        mtx->m[2][1] = 0;
        mtx->m[2][3] = -scaleW;
        mtx->m[3][0] = 0;
        mtx->m[3][1] = 0;
        mtx->m[3][3] = 0;
    }
    xScale = FX_GetDivResult();
    FX_InvAsyncImm(n - f);
    if (draw) {
        *port = xScale;
        *port = 0;
        *port = 0;
        *port = 0;
        *port = 0;
        *port = fovyCot;
        *port = 0;
        *port = 0;
        *port = 0;
        *port = 0;
    }
    if (mtx) {
        mtx->m[0][0] = xScale;
        mtx->m[1][1] = fovyCot;
    }
    invNearMinusFar = FX_GetDivResultFx64c();
    if (scaleW != FX32_ONE)
        invNearMinusFar = invNearMinusFar * scaleW / FX32_ONE;
    zScale = (((f + n) * invNearMinusFar + G3I_ROUND_HALF_32) >> 32);
    nearFar2 = FX_MUL(n << 1, f);
    wScale = ((invNearMinusFar * nearFar2 + G3I_ROUND_HALF_32) >> 32);
    if (draw) {
        *port = zScale;
        *port = -scaleW;
        *port = 0;
        *port = 0;
        *port = wScale;
        *port = 0;
    }
    if (mtx) {
        mtx->m[2][2] = zScale;
        mtx->m[3][2] = wScale;
    }
}

void G3i_LookAt_(const VecFx32 *camPos, const VecFx32 *camUp, const VecFx32 *target, int draw,
                 MtxFx43 *mtx) {
    VecFx32 vLook;
    VecFx32 vRight;
    VecFx32 vUp;
    fx32 tx;
    fx32 ty;
    fx32 tz;
    volatile s32 *port;

    vLook.x = camPos->x - target->x;
    vLook.y = camPos->y - target->y;
    vLook.z = camPos->z - target->z;
    VEC_Normalize(&vLook, &vLook);

    VEC_CrossProduct(camUp, &vLook, &vRight);
    VEC_Normalize(&vRight, &vRight);

    VEC_CrossProduct(&vLook, &vRight, &vUp);

    if (draw) {
        reg_G3_MTX_MODE = GX_MTXMODE_POSITION_VECTOR;
        port = &reg_G3_MTX_LOAD_4x3;
        *port = vRight.x;
        *port = vUp.x;
        *port = vLook.x;
        *port = vRight.y;
        *port = vUp.y;
        *port = vLook.y;
        *port = vRight.z;
        *port = vUp.z;
        *port = vLook.z;
    }

    tx = -VEC_DotProduct(camPos, &vRight);
    ty = -VEC_DotProduct(camPos, &vUp);
    tz = -VEC_DotProduct(camPos, &vLook);

    if (draw) {
        *port = tx;
        *port = ty;
        *port = tz;
    }

    if (mtx == 0) {
        return;
    }

    mtx->m[0][0] = vRight.x;
    mtx->m[0][1] = vUp.x;
    mtx->m[0][2] = vLook.x;
    mtx->m[1][0] = vRight.y;
    mtx->m[1][1] = vUp.y;
    mtx->m[1][2] = vLook.y;
    mtx->m[2][0] = vRight.z;
    mtx->m[2][1] = vUp.z;
    mtx->m[2][2] = vLook.z;
    mtx->m[3][0] = tx;
    mtx->m[3][1] = ty;
    mtx->m[3][2] = tz;
}

extern void G3_LoadTexMtxEnv(int *m) {
    reg_G3_MTX_MODE = GX_MTXMODE_TEXTURE;
    reg_G3_MTX_LOAD_4x4 = m[0] << 4;
    reg_G3_MTX_LOAD_4x4 = m[1] << 4;
    reg_G3_MTX_LOAD_4x4 = m[2] << 4;
    reg_G3_MTX_LOAD_4x4 = m[3] << 4;
    reg_G3_MTX_LOAD_4x4 = m[4] << 4;
    reg_G3_MTX_LOAD_4x4 = m[5] << 4;
    reg_G3_MTX_LOAD_4x4 = m[6] << 4;
    reg_G3_MTX_LOAD_4x4 = m[7] << 4;
    reg_G3_MTX_LOAD_4x4 = m[8] << 4;
    reg_G3_MTX_LOAD_4x4 = m[9] << 4;
    reg_G3_MTX_LOAD_4x4 = m[10] << 4;
    reg_G3_MTX_LOAD_4x4 = m[11] << 4;
    reg_G3_MTX_LOAD_4x4 = m[12];
    reg_G3_MTX_LOAD_4x4 = m[13];
    reg_G3_MTX_LOAD_4x4 = m[14];
    reg_G3_MTX_LOAD_4x4 = m[15];
}
