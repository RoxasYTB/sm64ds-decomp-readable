#include "nitro/fx/fx_types.h"
#include "menu/doodle/spring.h"
#include "menu/doodle/doodle.h"

void follower_integrate_xy(Ov007Follower *follower, int damping, int shift) {
    if (!(follower->flags & 1)) {
        if (follower->inv_mass == FX32_CONST(1.0)) {
            follower->velocity.x += (follower->force.x - FX_MUL(damping, follower->velocity.x)) >> shift;
            follower->velocity.y += (follower->force.y - FX_MUL(damping, follower->velocity.y)) >> shift;
        } else {
            follower->force.x -= FX_MUL(damping, follower->velocity.x);
            follower->force.y -= FX_MUL(damping, follower->velocity.y);
            follower->velocity.x += FX_MUL(follower->force.x, (follower->inv_mass >> shift));
            follower->velocity.y += FX_MUL(follower->force.y, (follower->inv_mass >> shift));
        }
        follower->target->x += follower->velocity.x >> shift;
        follower->target->y += follower->velocity.y >> shift;
    }

    follower->force.y = 0;
    follower->force.x = follower->force.y;
}
