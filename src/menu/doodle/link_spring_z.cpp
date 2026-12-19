#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "menu/doodle/spring.h"
#include "menu/doodle/doodle.h"

void Link_SpringZ(Ov007Link *link, int stiffness, int damping) {
    Ov007Follower *from = link->from;
    int stretch = from->target->z - link->to->target->z - link->dir.z;
    int springForce = FX_MUL(stiffness, stretch);
    int fromDamping = FX_MUL(damping, from->velocity.z);
    int pull = -springForce;
    from->force.z += pull - fromDamping;
    {
        Ov007Follower *to = link->to;
        int toDamping = FX_MUL(damping, to->velocity.z);
        to->force.z -= pull + toDamping;
    }
}
