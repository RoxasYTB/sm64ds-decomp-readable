#include "game/game_common.h"
#include "msl/msl_core.h"

extern "C" {
s16 vec3_horz_angle(const FxVec3* v0, const FxVec3* v1)
{
    fx32 dx = v1->x - v0->x;
    fx32 dz = v1->z - v0->z;
    return CoreLib::atan2(dx, dz);
}
}
