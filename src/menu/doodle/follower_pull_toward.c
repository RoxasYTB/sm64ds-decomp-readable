#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "menu/doodle/spring.h"
#include "nitro/fx/fx_coprocessor.h"
#include "menu/doodle/doodle.h"

int follower_pull_toward(Ov007Follower* follower, VecFx32* target, int pull, int reach, int snap_radius)
{
    int dx, dy, distance_squared, distance, pull_per_unit;
    s64 dx_wide, dy_wide;

    dx = target->x - follower->target->x;
    dy = target->y - follower->target->y;
    distance_squared = FX_MUL(dx, dx) + FX_MUL(dy, dy);
    dx_wide = dx;
    dy_wide = dy;

    if (distance_squared <= FX_MUL(snap_radius, snap_radius)) {
        follower->force.z = 0;
        follower->force.y = follower->force.z;
        follower->force.x = follower->force.y;
        follower->velocity.z = follower->force.x;
        follower->velocity.y = follower->velocity.z;
        follower->velocity.x = follower->velocity.y;
        *follower->target = *target;
        return PULL_SNAPPED;
    }

    if (distance_squared <= FX_MUL(reach, reach)) {
        distance = FX_Sqrt(distance_squared);
        pull_per_unit = FX_Div(pull, distance);

        follower->force.x += FX_MUL(pull_per_unit, dx_wide);
        follower->force.y += FX_MUL(pull_per_unit, dy_wide);
        return PULL_PULLED;
    }
    return PULL_OUT_OF_REACH;
}
