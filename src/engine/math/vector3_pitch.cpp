#include "game/game_common.h"
#include "msl/msl_core.h"
#include "engine/math/calc.h"

extern "C" {
s16 vec3_vert_angle(const Vector3* v1, const Vector3* v0)
{
    Vector3 diff;
    vec3_sub(&diff, v1, v0);
    fx32 horz_len = vec3_horz_len(&diff);
    return cstd::atan2(diff.y, horz_len);
}
}
