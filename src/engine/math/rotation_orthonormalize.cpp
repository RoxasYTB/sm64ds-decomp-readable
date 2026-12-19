#include "base_types.h"
#include "nitro/fx/fx_vector.h"

struct Matrix3X3Vecs {
    FxVec3 v0;
    FxVec3 v1;
    FxVec3 v2;
};

extern "C" void matrix3_x3_normalize_rows(const Matrix3X3Vecs* src, Matrix3X3Vecs* dst)
{
    VEC_Normalize(&src->v0, &dst->v0);
    VEC_Normalize(&src->v1, &dst->v1);
    VEC_Normalize(&src->v2, &dst->v2);
}
