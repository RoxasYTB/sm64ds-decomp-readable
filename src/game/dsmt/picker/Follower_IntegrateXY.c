#include "nitro/fx/fx.h"
#include "Ov007Spring.h"

/* One damped Euler step in x and y, as Follower_IntegrateZ does z:
 * damping is the factor, shift the step shift. Force is cleared either way. */
void Follower_IntegrateXY(Ov007Follower *follower, int damping, int shift) {
    if (!(follower->flags & 1)) {
        if (follower->invMass == FX32_CONST(1.0)) {
            follower->velocity.x += (follower->force.x - FX_MUL(damping, follower->velocity.x)) >> shift;
            follower->velocity.y += (follower->force.y - FX_MUL(damping, follower->velocity.y)) >> shift;
        } else {
            follower->force.x -= FX_MUL(damping, follower->velocity.x);
            follower->force.y -= FX_MUL(damping, follower->velocity.y);
            follower->velocity.x += FX_MUL(follower->force.x, (follower->invMass >> shift));
            follower->velocity.y += FX_MUL(follower->force.y, (follower->invMass >> shift));
        }
        follower->target->x += follower->velocity.x >> shift;
        follower->target->y += follower->velocity.y >> shift;
    }

    follower->force.y = 0;
    follower->force.x = follower->force.y;
}
