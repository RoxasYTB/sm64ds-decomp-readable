#include "game/game_common.h"
#include "nitro/cp/cp_square_root.h"
#include "engine/math/calc.h"
#include "menu/util/menu_math.h"

int math_find_nearest_point(VecFx32 *points, int count, VecFx32 *target, int max_distance,
                                   int *out_distance) {
    VecFx32 diff;
    long long distance_squared;
    int i;
    int nearest;
    long long nearest_squared = 0x7fffffffffffffffLL;
    for (i = 0; i < count; i++) {
        VEC_Subtract(points, target, &diff);
        distance_squared = (long long)diff.x * diff.x + (long long)diff.y * diff.y + (long long)diff.z * diff.z;
        points++;
        if (distance_squared < nearest_squared) {
            nearest = i;
            nearest_squared = distance_squared;
        }
    }
    if (max_distance < 0 || (long long)max_distance * max_distance >= nearest_squared) {
        CP_SetSqrt64((u64)nearest_squared << 2);
        if (out_distance != 0) {
            *out_distance = ((s32)CP_GetSqrtResult32() + 1) >> 1;
        }
        return nearest;
    }
    return -1;
}
