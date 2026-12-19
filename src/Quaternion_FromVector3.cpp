//cpp
#include "types.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_cp.h"
#include "math/CalcLib.h"

#define QUAT_DIV_MIN 4 /* |r4| must exceed this raw value before it is divided by */

extern "C" {

typedef struct {
    int x, y, z, w;
} Quat;

extern void Vec3_CrossInto(Vector3 *out, Vector3 *p, Vector3 *q, Vector3 *r);
extern const Quat sIdentityQuat = {0, 0, 0, 0x1000};

void Quaternion_FromVector3(Quat *out, Vector3 *a, Vector3 *b) {
    Vector3 vb, va, vb2, vcross;
    int r4, absr4, q;

    vb.x = b->x;
    vb.y = b->y;
    vb.z = b->z;
    va.x = a->x;
    va.y = a->y;
    va.z = a->z;
    if (NormalizeVec3IfNonZero(&vb) != 0 && NormalizeVec3IfNonZero(&va) != 0) {
        r4 = FX_Sqrt((VEC_DotProduct(&va, &vb) + FX32_ONE) << 1);
        vb2.x = vb.x;
        vb2.y = vb.y;
        vb2.z = vb.z;
        Vec3_CrossInto(&vcross, &vb, &va, &vb2);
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
        out->x = sIdentityQuat.x;
        out->y = sIdentityQuat.y;
        out->z = sIdentityQuat.z;
        out->w = sIdentityQuat.w;
        return;
    }
    out->x = sIdentityQuat.x;
    out->y = sIdentityQuat.y;
    out->z = sIdentityQuat.z;
    out->w = sIdentityQuat.w;
}
}
