#include "base_types.h"
#include "nitro/cp/cp_divide.h"
#include "nitro/cp/cp_square_root.h"
#include "nitro/fx/fx_types.h"
#include "menu/doodle/spring.h"
#include "menu/util/fixed_point.h"
#include "nitro/fx/fx_vector.h"
#include "menu/doodle/doodle.h"

void Link_SpringToLength(Ov007Link *link, int stiffness, int damping) {
    VecFx32 direction;
    s64 lengthSquared;
    int doubleLength, currentLength, speedAlong, negDamping, rest;
    VecFx32 fromAlong, toAlong;
    int stretch;

    VEC_Subtract(link->from->target, link->to->target, &direction);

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
