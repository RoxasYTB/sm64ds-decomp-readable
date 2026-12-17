#include "Ov007Spring.h"
#include "nitro/fx/fx_cp.h"
#include "Ov007MenuMem.h"

extern void Follower_Clear(void *follower);

/* Builds a follower that moves the position at `target`, with the given
 * fixed-point mass: invMass is its reciprocal (FX_Inv), set directly for a
 * mass of 1.0. */
Ov007Follower *Follower_Create(VecFx32 *target, int mass) {
    Ov007Follower *follower = MenuMem_Alloc(0, sizeof(Ov007Follower));
    Follower_Clear(follower);
    follower->target = target;
    if (mass == FX32_ONE)
        follower->invMass = FX32_ONE;
    else
        follower->invMass = FX_Inv(mass);
    return follower;
}
