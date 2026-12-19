#include "menu/doodle/spring.h"
#include "menu/doodle/doodle.h"

void follower_clear(Ov007Follower* follower)
{
    follower->force.z = 0;
    follower->force.y = follower->force.z;
    follower->force.x = follower->force.y;
    follower->velocity.z = follower->force.x;
    follower->velocity.y = follower->velocity.z;
    follower->velocity.x = follower->velocity.y;
    follower->target = 0;
    follower->inv_mass = FX32_CONST(1.0);
    follower->flags = 0;
}
