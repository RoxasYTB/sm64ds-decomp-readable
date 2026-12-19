#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "menu/doodle/spring.h"
#include "menu/doodle/doodle.h"

void Follower_IntegrateZ(Ov007Follower *follower, int damping, int shift) {
    if (!(follower->flags & 1)) {
        if (follower->invMass == FX32_CONST(1.0)) {
            follower->velocity.z += (follower->force.z - FX_MUL(damping, follower->velocity.z)) >> shift;
        } else {
            follower->force.z -= FX_MUL(damping, follower->velocity.z);
            follower->velocity.z += FX_MUL(follower->force.z, (follower->invMass >> shift));
        }
        follower->target->z += follower->velocity.z >> shift;
    }
    follower->force.z = 0;
}
