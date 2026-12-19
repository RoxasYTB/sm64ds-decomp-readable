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

void quaternion_from_vector3(quat* out, Vector3* a, Vector3* b)
{
    Vector3 vb, va, vb2, vcross;
    int r4, absr4, q;

    vb.x = b->x;
    vb.y = b->y;
    vb.z = b->z;
    va.x = a->x;
    va.y = a->y;
    va.z = a->z;
    if (normalize_vec3_if_non_zero(&vb) != 0 && normalize_vec3_if_non_zero(&va) != 0) {
        r4 = FX_Sqrt((VEC_DotProduct(&va, &vb) + FX32_ONE) << 1);
        vb2.x = vb.x;
        vb2.y = vb.y;
        vb2.z = vb.z;
        vec3_cross_into(&vcross, &vb, &va, &vb2);
        vb.x = vcross.x;
        vb.y = vcross.y;
        vb.z = vcross.z;
        absr4 = (r4 < 0) ? -r4 : r4;
        if (absr4 > QUAT_DIV_MIN) {
            q = FX_Div(FX32_ONE, r4);
            out->x = FX_MUL(vb.x, q);
            out->y = FX_MUL(vb.y, q);
            out->z = FX_MUL(vb.z, q);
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
