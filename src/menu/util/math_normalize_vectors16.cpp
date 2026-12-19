#include "game/game_common.h"
#include "menu/util/fixed_point.h"
#include "nitro/cp/cp_divide.h"
#include "nitro/cp/cp_square_root.h"
#include "menu/util/menu_math.h"

void math_normalize_vectors16(Vector316* v, int count, int do_clamp)
{
    int i;
    s64 len2;
    Vector316* following;
    s64 next_len2;
    int root;
    s64 reciprocal;
    s64 scale;

    len2 = v->x * v->x + v->y * v->y + v->z * v->z;
    CP_SetDiv64_64((u64)RECIPROCAL_NUMERATOR_Q24 << 32, len2);
    CP_SetSqrt64((u64)len2 << 2);

    if (count > 1) {
        i = 1;
        following = v + 1;
        do {
            next_len2 = following->x * following->x + following->y * following->y + following->z * following->z;
            CP_WaitSqrt();
            root = CP_GetSqrtResultImm32();
            CP_SetSqrtImm64((u64)next_len2 << 2);
            CP_WaitDiv();
            reciprocal = CP_GetDivResultImm64();
            CP_SetDivImm64_64((u64)RECIPROCAL_NUMERATOR_Q24 << 32, next_len2);
            scale = reciprocal * root;
            v->x = (s16)((scale * v->x + (1LL << 44)) >> 45);
            v->y = (s16)((scale * v->y + (1LL << 44)) >> 45);
            v->z = (s16)((scale * v->z + (1LL << 44)) >> 45);
            if (do_clamp != 0) {
                if (v->x > NORMAL_COMPONENT_MAX)
                    v->x = NORMAL_COMPONENT_MAX;
                if (v->y > NORMAL_COMPONENT_MAX)
                    v->y = NORMAL_COMPONENT_MAX;
                if (v->z > NORMAL_COMPONENT_MAX)
                    v->z = NORMAL_COMPONENT_MAX;
            }
            v = following;
            following = following + 1;
            i++;
        } while (i < count);
    }

    CP_WaitSqrt();
    root = CP_GetSqrtResultImm32();
    CP_WaitDiv();
    reciprocal = CP_GetDivResultImm64();
    scale = reciprocal * root;
    v->x = (s16)((scale * v->x + (1LL << 44)) >> 45);
    v->y = (s16)((scale * v->y + (1LL << 44)) >> 45);
    v->z = (s16)((scale * v->z + (1LL << 44)) >> 45);
    if (do_clamp != 0) {
        if (v->x > NORMAL_COMPONENT_MAX)
            v->x = NORMAL_COMPONENT_MAX;
        if (v->y > NORMAL_COMPONENT_MAX)
            v->y = NORMAL_COMPONENT_MAX;
        if (v->z > NORMAL_COMPONENT_MAX)
            v->z = NORMAL_COMPONENT_MAX;
    }
}
