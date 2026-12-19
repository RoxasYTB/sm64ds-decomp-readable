#include "types.h"
#include "nitro/cp/divider.h"
#include "nitro/cp/sqrt.h"
#include "nitro/fx/fx.h"
#include "Ov007Spring.h"
#include "Ov007Fixed.h"
#include "nitro/fx/fx_vec.h"

/* PointList_StepSprings's spring step that holds the link's rest length: adds
 * -stiffness times the stretch along the unit from - to direction into each
 * end's force (opposite signs), then damps each end's velocity along that
 * direction by damping. */
void Link_SpringToLength(Ov007Link *link, int stiffness, int damping) {
    VecFx32 direction;
    s64 lengthSquared;
    int doubleLength, currentLength, speedAlong, negDamping, rest;
    VecFx32 fromAlong, toAlong;
    int stretch;

    VEC_Subtract(link->from->target, link->to->target, &direction);

    /* written x first; the compiler loads y first, as the cartridge does */
    lengthSquared = (s64)(direction.x) * (direction.x);
    lengthSquared += (s64)(direction.y) * (direction.y);
    lengthSquared += (s64)(direction.z) * (direction.z);

    CP_SetSqrt64((u64)lengthSquared << 2);
    CP_SetDiv64_64((u64)RECIPROCAL_NUMERATOR_Q24 << 32, (u64)lengthSquared);

    CP_WaitSqrt();

    rest = link->length;
    doubleLength = CP_GetSqrtResultImm32();
    currentLength = (doubleLength + 1) / 2;

    stretch = currentLength - rest;
    stiffness = FX_MUL(stretch, stiffness);
    stiffness = -stiffness;

    CP_WaitDiv();

    {
        /* The register read, not CP_GetDivResultImm64(): the inline's
           return temporary takes a different register pair. */
        s64 inverseScale = (s64)doubleLength * *(volatile s64 *)REG_DIV_RESULT_ADDR;
        direction.x = (int)((inverseScale * direction.x + (1LL << 44)) >> 45);
        direction.y = (int)((inverseScale * direction.y + (1LL << 44)) >> 45);
        direction.z = (int)((inverseScale * direction.z + (1LL << 44)) >> 45);
    }

    VEC_MultAdd(stiffness, &direction, &link->from->force, &link->from->force);
    VEC_MultAdd(-stiffness, &direction, &link->to->force, &link->to->force);

    speedAlong = VEC_DotProduct(&direction, &link->from->velocity);
    fromAlong.x = (int)(((s64)speedAlong * direction.x) >> 12);
    fromAlong.y = (int)(((s64)speedAlong * direction.y) >> 12);
    fromAlong.z = (int)(((s64)speedAlong * direction.z) >> 12);

    speedAlong = VEC_DotProduct(&direction, &link->to->velocity);
    toAlong.x = (int)(((s64)speedAlong * direction.x) >> 12);
    toAlong.y = (int)(((s64)speedAlong * direction.y) >> 12);
    toAlong.z = (int)(((s64)speedAlong * direction.z) >> 12);

    negDamping = -damping;
    VEC_MultAdd(negDamping, &fromAlong, &link->from->force, &link->from->force);
    VEC_MultAdd(negDamping, &toAlong, &link->to->force, &link->to->force);
}
