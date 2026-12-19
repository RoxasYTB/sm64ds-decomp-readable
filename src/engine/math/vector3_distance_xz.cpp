#include "game/game_common.h"
#include "msl/msl_core.h"

extern "C" {
fx32 vec3_horz_dist(const FxVec3* a, const FxVec3* b)
{
    fx32 dx = a->x - b->x;
    fx32 dz = a->z - b->z;
    long long sq = (long long)dx * dx;
    sq += (long long)dz * dz;
    return CoreLib::sqrt((u64)sq);
}
}
