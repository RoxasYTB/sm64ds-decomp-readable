#include "game/game_common.h"
#include "msl/msl_core.h"

extern "C" {
fx32 vec3_dist(const VecFx32* a, const VecFx32* b)
{
    fx32 dx = a->x - b->x;
    fx32 angle_y = a->y;
    long long sq = (long long)dx * dx;
    fx32 by = b->y;
    fx32 angle_z = a->z;
    angle_y -= by;
    fx32 bz = b->z;
    sq += (long long)angle_y * angle_y;
    angle_y = angle_z - bz;
    sq += (long long)angle_y * angle_y;
    return CoreLib::sqrt((u64)sq);
}
}
