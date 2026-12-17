//cpp
#include "types.h"
#include "nitro/cp/sqrt.h"

extern "C" {
inline s64 Widen64(int value) {
    return (s64)value;
}

/* Math_FindNearestPoint on separate x/y coordinate arrays: the index of the
 * point nearest (x, y) and its distance in *outDistance, or -1 when it is
 * farther than maxDistance (a negative maxDistance accepts any distance). */
int Math_FindNearestPointXY(int *xs, int *ys, int count, int x, int y, int maxDistance, int *outDistance) {
    int i;
    int nearest = -1;
    s64 nearestSquared = 0x7fffffffffffffffLL; /* the largest s64 */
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
}
