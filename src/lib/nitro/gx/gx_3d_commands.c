#include "nitro/gx/gx_3d_util.h"
#include "engine/math/matrix_types.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/gx/gx_3d_immediate_commands.h"
#include "engine/math/calc.h"
#include "nitro/hw/io_registers.h"

#define G3I_ROUND_HALF_32 0x80000000LL

static inline void FX_DivAsyncImm(fx32 numer, fx32 denom)
{
    reg_CP_DIV_NUMER = (u64)(u32)numer << 32;
    reg_CP_DIV_DENOM = (u32)denom;
}

static inline void FX_InvAsyncImm(fx32 denom)
{
    reg_CP_DIV_NUMER = (u64)FX32_ONE << 32;
    reg_CP_DIV_DENOM = (u32)denom;
}

void G3i_PerspectiveW_(
        fx32 fovy_sin, fx32 fovy_cos, fx32 aspect, fx32 n, fx32 f, fx32 scale_w, int draw, Mat4x3* mtxp
)
{
    MtxFx44* matrix = (MtxFx44*)mtxp;
    fx32 fovy_cot;
    volatile s32* port;
    fx32 x_scale;
    fx64c inv_near_minus_far;
    fx32 z_scale;
    fx32 near_far2;
    fx32 w_scale;

    fovy_cot = FX_Div(fovy_cos, fovy_sin);
    if (scale_w != FX32_ONE)
        fovy_cot = fovy_cot * scale_w / FX32_ONE;

    FX_DivAsyncImm(fovy_cot, aspect);
    if (draw) {
        reg_G3_MTX_MODE = GX_MTXMODE_PROJECTION;
        port = &reg_G3_MTX_LOAD_4x4;
    }
    if (matrix) {
        matrix->m[0][1] = 0;
        matrix->m[0][2] = 0;
        matrix->m[0][3] = 0;
        matrix->m[1][0] = 0;
        matrix->m[1][2] = 0;
        matrix->m[1][3] = 0;
        matrix->m[2][0] = 0;
        matrix->m[2][1] = 0;
        matrix->m[2][3] = -scale_w;
        matrix->m[3][0] = 0;
        matrix->m[3][1] = 0;
        matrix->m[3][3] = 0;
    }
    x_scale = FX_GetDivResult();
    FX_InvAsyncImm(n - f);
    if (draw) {
        *port = x_scale;
        *port = 0;
        *port = 0;
        *port = 0;
        *port = 0;
        *port = fovy_cot;
        *port = 0;
        *port = 0;
        *port = 0;
        *port = 0;
    }
    if (matrix) {
        matrix->m[0][0] = x_scale;
        matrix->m[1][1] = fovy_cot;
    }
    inv_near_minus_far = FX_GetDivResultFx64c();
    if (scale_w != FX32_ONE)
        inv_near_minus_far = inv_near_minus_far * scale_w / FX32_ONE;
    z_scale = (((f + n) * inv_near_minus_far + G3I_ROUND_HALF_32) >> 32);
    near_far2 = FX_MUL(n << 1, f);
    w_scale = ((inv_near_minus_far * near_far2 + G3I_ROUND_HALF_32) >> 32);
    if (draw) {
        *port = z_scale;
        *port = -scale_w;
        *port = 0;
        *port = 0;
        *port = w_scale;
        *port = 0;
    }
    if (matrix) {
        matrix->m[2][2] = z_scale;
        matrix->m[3][2] = w_scale;
    }
}

void G3i_LookAt_(const VecFx32* camPos, const VecFx32* camUp, const VecFx32* target, int draw, MtxFx43* matrix)
{
    VecFx32 v_look;
    VecFx32 v_right;
    VecFx32 v_up;
    fx32 tx;
    fx32 ty;
    fx32 tz;
    volatile s32* port;

    v_look.x = camPos->x - target->x;
    v_look.y = camPos->y - target->y;
    v_look.z = camPos->z - target->z;
    VEC_Normalize(&v_look, &v_look);

    VEC_CrossProduct(camUp, &v_look, &v_right);
    VEC_Normalize(&v_right, &v_right);

    VEC_CrossProduct(&v_look, &v_right, &v_up);

    if (draw) {
        reg_G3_MTX_MODE = GX_MTXMODE_POSITION_VECTOR;
        port = &reg_G3_MTX_LOAD_4x3;
        *port = v_right.x;
        *port = v_up.x;
        *port = v_look.x;
        *port = v_right.y;
        *port = v_up.y;
        *port = v_look.y;
        *port = v_right.z;
        *port = v_up.z;
        *port = v_look.z;
    }

    tx = -VEC_DotProduct(camPos, &v_right);
    ty = -VEC_DotProduct(camPos, &v_up);
    tz = -VEC_DotProduct(camPos, &v_look);

    if (draw) {
        *port = tx;
        *port = ty;
        *port = tz;
    }

    if (matrix == 0) {
        return;
    }

    matrix->m[0][0] = v_right.x;
    matrix->m[0][1] = v_up.x;
    matrix->m[0][2] = v_look.x;
    matrix->m[1][0] = v_right.y;
    matrix->m[1][1] = v_up.y;
    matrix->m[1][2] = v_look.y;
    matrix->m[2][0] = v_right.z;
    matrix->m[2][1] = v_up.z;
    matrix->m[2][2] = v_look.z;
    matrix->m[3][0] = tx;
    matrix->m[3][1] = ty;
    matrix->m[3][2] = tz;
}

extern void G3_LoadTexMtxEnv(int* m)
{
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
