#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "menu/doodle/spring.h"
#include "menu/doodle/doodle.h"

void link_spring_z(Ov007Link *link, int stiffness, int damping) {
    Ov007Follower *from = link->from;
    int stretch = from->target->z - link->to->target->z - link->dir.z;
    int spring_force = FX_MUL(stiffness, stretch);
    int from_damping = FX_MUL(damping, from->velocity.z);
    int pull = -spring_force;
    from->force.z += pull - from_damping;
    {
        Ov007Follower *to = link->to;
        int to_damping = FX_MUL(damping, to->velocity.z);
        to->force.z -= pull + to_damping;
    }
}
