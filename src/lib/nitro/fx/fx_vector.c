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
    s64 sq = (s64)v->x * v->x;
    sq += (s64)v->y * v->y;
    sq += (s64)v->z * v->z;
    sq <<= 2;
    CP_SetSqrt64((u64)sq);
    return ((s32)CP_GetSqrtResult32() + 1) >> 1;
}

fx32 VEC_Fx16Mag(const VecFx16* v)
{
    s64 sq = v->x * v->x;
    sq += v->y * v->y;
    sq += v->z * v->z;
    sq <<= 2;
    CP_SetSqrt64(sq);
    return ((s32)CP_GetSqrtResult32() + 1) >> 1;
}

void VEC_Normalize(const VecFx32* v, VecFx32* output)
{
    s64 sq;
    int length;
    s64 recip;
    s64 scale;
    s64 prod;

    sq = (s64)v->x * v->x;
    sq += (s64)v->y * v->y;
    sq += (s64)v->z * v->z;

    CP_SetDiv64_64((u64)FX32_ONE * FX32_ONE << 32, sq);
    sq <<= 2;
    CP_SetSqrt64(sq);

    length = CP_GetSqrtResult32();
    recip = CP_GetDivResult64();

    scale = recip * length;

    prod = scale * v->x;
    output->x = ((prod + (1LL << 44)) >> 45);
    prod = scale * v->y;
    output->y = ((prod + (1LL << 44)) >> 45);
    prod = scale * v->z;
    output->z = ((prod + (1LL << 44)) >> 45);
}

void VEC_Fx16Normalize(const VecFx16* input, VecFx16* output)
{
    u64 sq;
    int sqrtResult;
    s64 div_result;
    s64 scale;
    s64 prod;

    sq = (input->x * input->x);
    sq += (input->y * input->y);
    sq += (input->z * input->z);

    CP_SetDiv64_64((u64)FX32_ONE * FX32_ONE << 32, sq);
    CP_SetSqrt64(sq << 2);

    sqrtResult = CP_GetSqrtResult32();
    div_result = CP_GetDivResult64();

    scale = div_result * (s64)sqrtResult;

    prod = scale * (s64)input->x;
    output->x = ((prod + (1LL << 44)) >> 45);
    prod = scale * (s64)input->y;
    output->y = ((prod + (1LL << 44)) >> 45);
    prod = scale * (s64)input->z;
    output->z = ((prod + (1LL << 44)) >> 45);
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
    long long sq = (long long)delta_x * delta_x;
    fx32 delta_y = a->y - b->y;
    fx32 delta_z;
    sq += (long long)delta_y * delta_y;
    delta_z = a->z - b->z;
    sq += (long long)delta_z * delta_z;
    sq <<= 2;
    CP_SetSqrt64((u64)sq);
    return ((s32)CP_GetSqrtResult32() + 1) >> 1;
}
