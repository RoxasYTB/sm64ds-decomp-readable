#include "game/game_common.h"
#include "msl/msl_core.h"

extern "C" {
fx32 vec3_horz_len(const FxVec3* v)
{
    long long sq = (long long)v->x * v->x;
    sq += (long long)v->z * v->z;
    return CoreLib::sqrt(sq);
}
}
