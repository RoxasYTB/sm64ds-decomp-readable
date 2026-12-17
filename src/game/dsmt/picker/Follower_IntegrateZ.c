#include "types.h"
#include "nitro/fx/fx.h"
#include "Ov007Spring.h"

/* One damped Euler step on the z axis, the z-only form of
 * Follower_IntegrateXYZ: a is the damping factor, s the step shift. */
void Follower_IntegrateZ(Ov007Follower *follower, int a, int s) {
    if (!(follower->flags & 1)) {
        if (follower->invMass == 0x1000) {
            follower->velocity.z += (follower->force.z - FX_MUL(a, follower->velocity.z)) >> s;
        } else {
            follower->force.z -= FX_MUL(a, follower->velocity.z);
            follower->velocity.z += FX_MUL(follower->force.z, (follower->invMass >> s));
        }
        follower->target->z += follower->velocity.z >> s;
    }
    follower->force.z = 0;
}
