#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/calc.h"

#define QUAT_DIV_MIN 4

extern "C" {
typedef struct {
    int x, y, z, w;
} quat;

extern const quat s_identity_quat = { 0, 0, 0, 0x1000 };

void quaternion_from_vector3(quat* out, FxVec3* a, FxVec3* b)
{
    FxVec3 vec_b, vec_a, vb2, vcross;
    int r4, absr4, follow;

    vec_b.x = b->x;
    vec_b.y = b->y;
    vec_b.z = b->z;
    vec_a.x = a->x;
    vec_a.y = a->y;
    vec_a.z = a->z;
    if (normalize_vec3_if_non_zero(&vec_b) != 0 && normalize_vec3_if_non_zero(&vec_a) != 0) {
        r4 = FX_Sqrt((VEC_DotProduct(&vec_a, &vec_b) + FX32_ONE) << 1);
        vb2.x = vec_b.x;
        vb2.y = vec_b.y;
        vb2.z = vec_b.z;
        vec3_cross_into(&vcross, &vec_b, &vec_a, &vb2);
        vec_b.x = vcross.x;
        vec_b.y = vcross.y;
        vec_b.z = vcross.z;
        absr4 = (r4 < 0) ? -r4 : r4;
        if (absr4 > QUAT_DIV_MIN) {
            follow = FX_Div(FX32_ONE, r4);
            out->x = FX_MUL(vec_b.x, follow);
            out->y = FX_MUL(vec_b.y, follow);
            out->z = FX_MUL(vec_b.z, follow);
            out->w = r4 >> 1;
            return;
        }
        out->x = s_identity_quat.x;
        out->y = s_identity_quat.y;
        out->z = s_identity_quat.z;
        out->w = s_identity_quat.w;
        return;
    }
    out->x = s_identity_quat.x;
    out->y = s_identity_quat.y;
    out->z = s_identity_quat.z;
    out->w = s_identity_quat.w;
}
}
