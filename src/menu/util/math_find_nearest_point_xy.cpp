#include "base_types.h"
#include "nitro/cp/cp_square_root.h"
#include "menu/util/menu_math.h"

inline s64 Widen64(int value) {
    return (s64)value;
}

int Math_FindNearestPointXY(int *xs, int *ys, int count, int x, int y, int maxDistance, int *outDistance) {
    int i;
    int nearest = -1;
    s64 nearestSquared = 0x7fffffffffffffffLL;
    s64 distanceSquared;
    int dx;
    int dy;
    for (i = 0; i < count; i++) {
        dy = y - ys[i];
        dx = x - xs[i];
        distanceSquared = (Widen64(dy) * dy) + (((s64)dx) * dx);
        if (distanceSquared < nearestSquared) {
            nearest = i;
            nearestSquared = distanceSquared;
        }
    }

    if ((maxDistance < 0) || ((Widen64(maxDistance) * maxDistance) >= nearestSquared)) {
        CP_SetSqrt64((u64)nearestSquared << 2);
        if (outDistance) {
            *outDistance = ((s32)CP_GetSqrtResult32() + 1) >> 1;
        }
        return nearest;
    }
    return -1;
}
