#include "base_types.h"
#include "nitro/cp/cp_square_root.h"
#include "menu/util/menu_math.h"

inline s64 widen64(int value)
{
    return (s64)value;
}

int math_find_nearest_point_xy(int* xs, int* ys, int count, int x, int y, int max_distance, int* out_distance)
{
    int i;
    int nearest = -1;
    s64 nearest_squared = 0x7fffffffffffffffLL;
    s64 distance_squared;
    int dx;
    int dy;
    for (i = 0; i < count; i++) {
        dy = y - ys[i];
        dx = x - xs[i];
        distance_squared = (widen64(dy) * dy) + (((s64)dx) * dx);
        if (distance_squared < nearest_squared) {
            nearest = i;
            nearest_squared = distance_squared;
        }
    }

    if ((max_distance < 0) || ((widen64(max_distance) * max_distance) >= nearest_squared)) {
        CP_SetSqrt64((u64)nearest_squared << 2);
        if (out_distance) {
            *out_distance = ((s32)CP_GetSqrtResult32() + 1) >> 1;
        }
        return nearest;
    }
    return -1;
}
