#include "base_types.h"
#include "nitro/cp/cp_divide.h"
#include "nitro/cp/cp_square_root.h"
#include "nitro/fx/fx_types.h"
#include "menu/doodle/spring.h"
#include "menu/util/fixed_point.h"
#include "nitro/fx/fx_vector.h"
#include "menu/doodle/doodle.h"

void link_spring_to_length(Ov007Link *link, int stiffness, int damping) {
    VecFx32 direction;
    s64 length_squared;
    int double_length, current_length, speed_along, neg_damping, rest;
    VecFx32 from_along, to_along;
    int stretch;

    VEC_Subtract(link->from->target, link->to->target, &direction);

    length_squared = (s64)(direction.x) * (direction.x);
    length_squared += (s64)(direction.y) * (direction.y);
    length_squared += (s64)(direction.z) * (direction.z);

    CP_SetSqrt64((u64)length_squared << 2);
    CP_SetDiv64_64((u64)RECIPROCAL_NUMERATOR_Q24 << 32, (u64)length_squared);

    CP_WaitSqrt();

    rest = link->length;
    double_length = CP_GetSqrtResultImm32();
    current_length = (double_length + 1) / 2;

    stretch = current_length - rest;
    stiffness = FX_MUL(stretch, stiffness);
    stiffness = -stiffness;

    CP_WaitDiv();

    {
        s64 inverse_scale = (s64)double_length * *(volatile s64 *)REG_DIV_RESULT_ADDR;
        direction.x = (int)((inverse_scale * direction.x + (1LL << 44)) >> 45);
        direction.y = (int)((inverse_scale * direction.y + (1LL << 44)) >> 45);
        direction.z = (int)((inverse_scale * direction.z + (1LL << 44)) >> 45);
    }

    VEC_MultAdd(stiffness, &direction, &link->from->force, &link->from->force);
    VEC_MultAdd(-stiffness, &direction, &link->to->force, &link->to->force);

    speed_along = VEC_DotProduct(&direction, &link->from->velocity);
    from_along.x = (int)(((s64)speed_along * direction.x) >> 12);
    from_along.y = (int)(((s64)speed_along * direction.y) >> 12);
    from_along.z = (int)(((s64)speed_along * direction.z) >> 12);

    speed_along = VEC_DotProduct(&direction, &link->to->velocity);
    to_along.x = (int)(((s64)speed_along * direction.x) >> 12);
    to_along.y = (int)(((s64)speed_along * direction.y) >> 12);
    to_along.z = (int)(((s64)speed_along * direction.z) >> 12);

    neg_damping = -damping;
    VEC_MultAdd(neg_damping, &from_along, &link->from->force, &link->from->force);
    VEC_MultAdd(neg_damping, &to_along, &link->to->force, &link->to->force);
}
