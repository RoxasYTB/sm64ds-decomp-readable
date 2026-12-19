#include "nitro/fx/fx_types.h"
#include "engine/math/matrix_types.h"
#include "engine/math/quaternion_ops.h"

void matrix3_x3_from_quaternion(const struct Quaternion* q, struct Matrix3x3* m_f)
{
    m_f->m[0][0] = FX32_ONE - ((FX_MUL(q->y, q->y) + FX_MUL(q->z, q->z)) << 1);
    m_f->m[0][1] = (FX_MUL(q->x, q->y) + FX_MUL(q->w, q->z)) << 1;
    m_f->m[0][2] = (FX_MUL(q->x, q->z) - FX_MUL(q->w, q->y)) << 1;
    m_f->m[1][0] = (FX_MUL(q->x, q->y) - FX_MUL(q->w, q->z)) << 1;
    m_f->m[1][1] = FX32_ONE - ((FX_MUL(q->x, q->x) + FX_MUL(q->z, q->z)) << 1);
    m_f->m[1][2] = (FX_MUL(q->y, q->z) + FX_MUL(q->w, q->x)) << 1;
    m_f->m[2][0] = (FX_MUL(q->w, q->y) + FX_MUL(q->x, q->z)) << 1;
    m_f->m[2][1] = (FX_MUL(q->y, q->z) - FX_MUL(q->w, q->x)) << 1;
    m_f->m[2][2] = FX32_ONE - ((FX_MUL(q->x, q->x) + FX_MUL(q->y, q->y)) << 1);
}
