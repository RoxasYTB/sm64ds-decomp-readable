#include "Ov007Spring.h"

/* Clears a follower: at rest, no target, unit inverse mass, no flags. */
void Follower_Clear(Ov007Follower *follower) {
    follower->force.z = 0;
    follower->force.y = follower->force.z;
    follower->force.x = follower->force.y;
    follower->velocity.z = follower->force.x;
    follower->velocity.y = follower->velocity.z;
    follower->velocity.x = follower->velocity.y;
    follower->target = 0;
    follower->invMass = FX32_CONST(1.0);
    follower->flags = 0;
}
