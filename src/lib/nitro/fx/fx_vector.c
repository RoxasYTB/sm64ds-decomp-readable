#include "base_types.h"
#include "nitro/cp/cp_divide.h"
#include "nitro/cp/cp_square_root.h"
#include "nitro/fx/fx_vector.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/unit_scales.h"

void VEC_Add(const VecFx32* a, const VecFx32* b, VecFx32* c)
{
    c->x = a->x + b->x;
    c->y = a->y + b->y;
    c->z = a->z + b->z;
}

void VEC_Subtract(const VecFx32* a, const VecFx32* b, VecFx32* c)
{
    c->x = a->x - b->x;
    c->y = a->y - b->y;
    c->z = a->z - b->z;
}

fx32 VEC_DotProduct(const VecFx32* a, const VecFx32* b)
{
    long long sum = (long long)a->x * b->x + (long long)a->y * b->y + (long long)a->z * b->z;
    return (fx32)((sum + FX32_CONST(0.5)) >> FX32_SHIFT);
}

void VEC_CrossProduct(const VecFx32* a, const VecFx32* b, VecFx32* output)
{
    long long cx = (long long)a->y * b->z - (long long)a->z * b->y;
    long long cy = (long long)a->z * b->x - (long long)a->x * b->z;
    long long cz = (long long)a->x * b->y - (long long)a->y * b->x;
    output->x = (int)((cx + FX32_CONST(0.5)) >> FX32_SHIFT);
    output->y = (int)((cy + FX32_CONST(0.5)) >> FX32_SHIFT);
    output->z = (int)((cz + FX32_CONST(0.5)) >> FX32_SHIFT);
}

fx32 VEC_Mag(const VecFx32* v)
{
    s64 square = (s64)v->x * v->x;
    square += (s64)v->y * v->y;
    square += (s64)v->z * v->z;
    square <<= 2;
    CP_SetSqrt64((u64)square);
    return ((s32)CP_GetSqrtResult32() + 1) >> 1;
}

fx32 VEC_Fx16Mag(const VecFx16* v)
{
    s64 square = v->x * v->x;
    square += v->y * v->y;
    square += v->z * v->z;
    square <<= 2;
    CP_SetSqrt64(square);
    return ((s32)CP_GetSqrtResult32() + 1) >> 1;
}

void VEC_Normalize(const VecFx32* v, VecFx32* output)
{
    s64 square;
    int length;
    s64 reciprocal;
    s64 scale;
    s64 product;

    square = (s64)v->x * v->x;
    square += (s64)v->y * v->y;
    square += (s64)v->z * v->z;

    CP_SetDiv64_64((u64)FX32_ONE * FX32_ONE << 32, square);
    square <<= 2;
    CP_SetSqrt64(square);

    length = CP_GetSqrtResult32();
    reciprocal = CP_GetDivResult64();

    scale = reciprocal * length;

    product = scale * v->x;
    output->x = ((product + (1LL << 44)) >> 45);
    product = scale * v->y;
    output->y = ((product + (1LL << 44)) >> 45);
    product = scale * v->z;
    output->z = ((product + (1LL << 44)) >> 45);
}

void VEC_Fx16Normalize(const VecFx16* input, VecFx16* output)
{
    u64 square;
    int sqrtResult;
    s64 div_result;
    s64 scale;
    s64 product;

    square = (input->x * input->x);
    square += (input->y * input->y);
    square += (input->z * input->z);

    CP_SetDiv64_64((u64)FX32_ONE * FX32_ONE << 32, square);
    CP_SetSqrt64(square << 2);

    sqrtResult = CP_GetSqrtResult32();
    div_result = CP_GetDivResult64();

    scale = div_result * (s64)sqrtResult;

    product = scale * (s64)input->x;
    output->x = ((product + (1LL << 44)) >> 45);
    product = scale * (s64)input->y;
    output->y = ((product + (1LL << 44)) >> 45);
    product = scale * (s64)input->z;
    output->z = ((product + (1LL << 44)) >> 45);
}

void VEC_MultAdd(fx32 s, const VecFx32* a, const VecFx32* b, VecFx32* output)
{
    output->x = b->x + (fx32)(((fx64)s * a->x) >> FX32_SHIFT);
    output->y = b->y + (fx32)(((fx64)s * a->y) >> FX32_SHIFT);
    output->z = b->z + (fx32)(((fx64)s * a->z) >> FX32_SHIFT);
}

fx32 VEC_Distance(const VecFx32* a, const VecFx32* b)
{
    fx32 delta_x = a->x - b->x;
    long long square = (long long)delta_x * delta_x;
    fx32 delta_y = a->y - b->y;
    fx32 delta_z;
    square += (long long)delta_y * delta_y;
    delta_z = a->z - b->z;
    square += (long long)delta_z * delta_z;
    square <<= 2;
    CP_SetSqrt64((u64)square);
    return ((s32)CP_GetSqrtResult32() + 1) >> 1;
}
