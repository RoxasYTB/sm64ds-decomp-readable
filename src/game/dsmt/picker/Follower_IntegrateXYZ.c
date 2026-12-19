#include "nitro/fx/fx_vec.h"
#include "Ov007Spring.h"

/* One damped Euler step in x, y and z, the 3D form of Follower_IntegrateXY;
 * here the direct path replaces velocity with the damped force. */
void Follower_IntegrateXYZ(Ov007Follower *follower, int damping, int shift) {
    if ((follower->flags & 1) == 0) {
        VEC_MultAdd(-damping, &follower->velocity, &follower->force, &follower->force);
        if (follower->invMass == FX32_CONST(1.0)) {
            follower->velocity.x = follower->force.x >> shift;
            follower->velocity.y = follower->force.y >> shift;
            follower->velocity.z = follower->force.z >> shift;
        } else {
            VEC_MultAdd(follower->invMass >> shift, &follower->force, &follower->velocity, &follower->velocity);
        }
        follower->target->x += follower->velocity.x >> shift;
        follower->target->y += follower->velocity.y >> shift;
        follower->target->z += follower->velocity.z >> shift;
    }
    follower->force.z = 0;
    follower->force.y = follower->force.z;
    follower->force.x = follower->force.y;
}
