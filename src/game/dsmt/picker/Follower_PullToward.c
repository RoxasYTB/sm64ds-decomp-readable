#include "types.h"
#include "nitro/fx/fx.h"
#include "Ov007Spring.h"
#include "nitro/fx/fx_cp.h"

/* Pulls follower f toward target. Within snapRadius it snaps onto target,
 * its velocity and force cleared (returns 2). Within reach, a force of
 * strength pull along the offset is added (returns 1). Otherwise returns 0. */
int Follower_PullToward(Ov007Follower *follower, VecFx32 *target, int pull, int reach, int snapRadius) {
    int dx, dy, sum, spd, ratio;
    s64 sdx, sdy;

    dx = target->x - follower->target->x;
    dy = target->y - follower->target->y;
    sum = FX_MUL(dx, dx) + FX_MUL(dy, dy);
    sdx = dx;
    sdy = dy;

    if (sum <= FX_MUL(snapRadius, snapRadius)) {
        follower->force.z = 0;
        follower->force.y = follower->force.z;
        follower->force.x = follower->force.y;
        follower->velocity.z = follower->force.x;
        follower->velocity.y = follower->velocity.z;
        follower->velocity.x = follower->velocity.y;
        *follower->target = *target;
        return 2;
    }

    if (sum <= FX_MUL(reach, reach)) {
        spd = FX_Sqrt(sum);
        ratio = FX_Div(pull, spd);

        follower->force.x += FX_MUL(ratio, sdx);
        follower->force.y += FX_MUL(ratio, sdy);
        return 1;
    }
    return 0;
}
