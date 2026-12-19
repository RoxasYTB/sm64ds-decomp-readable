#include "game/game_common.h"
#include "nitro/cp/cp_square_root.h"
#include "engine/math/calc.h"
#include "menu/util/menu_math.h"

int Math_FindNearestPoint(VecFx32 *points, int count, VecFx32 *target, int maxDistance,
                                   int *outDistance) {
    VecFx32 diff;
    long long distanceSquared;
    int i;
    int nearest;
    long long nearestSquared = 0x7fffffffffffffffLL;
    for (i = 0; i < count; i++) {
        VEC_Subtract(points, target, &diff);
        distanceSquared = (long long)diff.x * diff.x + (long long)diff.y * diff.y + (long long)diff.z * diff.z;
        points++;
        if (distanceSquared < nearestSquared) {
            nearest = i;
            nearestSquared = distanceSquared;
        }
    }
    if (maxDistance < 0 || (long long)maxDistance * maxDistance >= nearestSquared) {
        CP_SetSqrt64((u64)nearestSquared << 2);
        if (outDistance != 0) {
            *outDistance = ((s32)CP_GetSqrtResult32() + 1) >> 1;
        }
        return nearest;
    }
    return -1;
}
