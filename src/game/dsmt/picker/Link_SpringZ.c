#include "types.h"
#include "nitro/fx/fx.h"
#include "Ov007Spring.h"

/* PointList_StepSprings's mode 3: a damped spring along z only. The z offset
 * of from - to past dir.z, times stiffness (Q12), pulls it back toward
 * dir.z: from gets -stiffness * (offset - dir.z) and to the opposite. Each
 * end is damped by its own z velocity times damping. */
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
