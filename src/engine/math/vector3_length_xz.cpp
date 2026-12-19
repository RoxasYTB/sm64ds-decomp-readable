#include "game/game_common.h"
#include "msl/msl_core.h"

extern "C" {
fx32 Vec3_HorzLen(const Vector3 *v) {
    long long sq = (long long)v->x * v->x;
    sq += (long long)v->z * v->z;
    return cstd::sqrt(sq);
}
}
