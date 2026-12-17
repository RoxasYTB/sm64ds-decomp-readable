#include "types.h"
#include "nitro/fx/fx.h"
#include "Ov007Spring.h"
#include "nitro/fx/fx_cp.h"

/* Pulls the follower toward target. Within snapRadius it snaps onto target,
 * its velocity and force cleared; within reach, a force of strength pull
 * along the offset is added; farther away nothing happens. */
int Follower_PullToward(Ov007Follower *follower, VecFx32 *target, int pull, int reach, int snapRadius) {
    int dx, dy, distanceSquared, distance, pullPerUnit;
    s64 dxWide, dyWide;

    dx = target->x - follower->target->x;
    dy = target->y - follower->target->y;
    distanceSquared = FX_MUL(dx, dx) + FX_MUL(dy, dy);
    dxWide = dx;
    dyWide = dy;

    if (distanceSquared <= FX_MUL(snapRadius, snapRadius)) {
        follower->force.z = 0;
        follower->force.y = follower->force.z;
        follower->force.x = follower->force.y;
        follower->velocity.z = follower->force.x;
        follower->velocity.y = follower->velocity.z;
        follower->velocity.x = follower->velocity.y;
        *follower->target = *target;
        return PULL_SNAPPED;
    }

    if (distanceSquared <= FX_MUL(reach, reach)) {
        distance = FX_Sqrt(distanceSquared);
        pullPerUnit = FX_Div(pull, distance);

        follower->force.x += FX_MUL(pullPerUnit, dxWide);
        follower->force.y += FX_MUL(pullPerUnit, dyWide);
        return PULL_PULLED;
    }
    return PULL_OUT_OF_REACH;
}
