#include "nitro/fx/fx_types.h"
#include "engine/math/matrix_stack.h"
void matrix4_x3_add_scaled_product(const Mat4x3* lhs, const Mat4x3* rhs, Mat4x3* dst, fx32 t)
{
    fx32 scaled_00, scaled_01, scaled_02, scaled_10, scaled_11, scaled_12, scaled_20, scaled_21, scaled_22,
            scaled_tx, scaled_ty, scaled_tz;

    scaled_01 = FX_MUL(lhs->r.m[0][1], t);
    scaled_02 = FX_MUL(lhs->r.m[0][2], t);
    scaled_11 = FX_MUL(lhs->r.m[1][1], t);
    scaled_12 = FX_MUL(lhs->r.m[1][2], t);
    scaled_21 = FX_MUL(lhs->r.m[2][1], t);
    scaled_22 = FX_MUL(lhs->r.m[2][2], t);
    scaled_tx = FX_MUL(lhs->t.x, t);
    scaled_ty = FX_MUL(lhs->t.y, t);
    scaled_tz = FX_MUL(lhs->t.z, t);
    scaled_10 = FX_MUL(lhs->r.m[1][0], t);
    scaled_20 = FX_MUL(lhs->r.m[2][0], t);
    scaled_00 = FX_MUL(lhs->r.m[0][0], t);

    dst->r.m[0][0] += FX_MUL(rhs->r.m[0][0], scaled_00)
            + (FX_MUL(rhs->r.m[0][2], scaled_20) + FX_MUL(rhs->r.m[0][1], scaled_10));
    dst->r.m[1][0] += FX_MUL(rhs->r.m[1][0], scaled_00)
            + (FX_MUL(rhs->r.m[1][2], scaled_20) + FX_MUL(rhs->r.m[1][1], scaled_10));
    dst->r.m[2][0] += FX_MUL(rhs->r.m[2][0], scaled_00)
            + (FX_MUL(rhs->r.m[2][2], scaled_20) + FX_MUL(rhs->r.m[2][1], scaled_10));
    dst->t.x += scaled_tx
            + (FX_MUL(rhs->t.x, scaled_00) + (FX_MUL(rhs->t.z, scaled_20) + FX_MUL(rhs->t.y, scaled_10)));
    dst->r.m[0][1] += FX_MUL(rhs->r.m[0][0], scaled_01)
            + (FX_MUL(rhs->r.m[0][2], scaled_21) + FX_MUL(rhs->r.m[0][1], scaled_11));
    dst->r.m[1][1] += FX_MUL(rhs->r.m[1][0], scaled_01)
            + (FX_MUL(rhs->r.m[1][2], scaled_21) + FX_MUL(rhs->r.m[1][1], scaled_11));
    dst->r.m[2][1] += FX_MUL(rhs->r.m[2][0], scaled_01)
            + (FX_MUL(rhs->r.m[2][2], scaled_21) + FX_MUL(rhs->r.m[2][1], scaled_11));
    dst->t.y += scaled_ty
            + (FX_MUL(rhs->t.x, scaled_01) + (FX_MUL(rhs->t.z, scaled_21) + FX_MUL(rhs->t.y, scaled_11)));
    dst->r.m[0][2] += FX_MUL(rhs->r.m[0][0], scaled_02)
            + (FX_MUL(rhs->r.m[0][2], scaled_22) + FX_MUL(rhs->r.m[0][1], scaled_12));
    dst->r.m[1][2] += FX_MUL(rhs->r.m[1][0], scaled_02)
            + (FX_MUL(rhs->r.m[1][2], scaled_22) + FX_MUL(rhs->r.m[1][1], scaled_12));
    dst->r.m[2][2] += FX_MUL(rhs->r.m[2][0], scaled_02)
            + (FX_MUL(rhs->r.m[2][2], scaled_22) + FX_MUL(rhs->r.m[2][1], scaled_12));
    dst->t.z += scaled_tz
            + (FX_MUL(rhs->t.x, scaled_02) + (FX_MUL(rhs->t.z, scaled_22) + FX_MUL(rhs->t.y, scaled_12)));
}
