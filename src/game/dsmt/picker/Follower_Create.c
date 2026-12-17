#include "Ov007Spring.h"
#include "nitro/fx/fx_cp.h"
#include "Ov007MenuMem.h"

extern void Follower_Clear(void *o);

/* Builds a follower that moves the Q12 position at p, with mass q (Q12):
 * invMass is its fixed-point reciprocal (FX_Inv), 0x1000 directly
 * for q = 1.0. */
Ov007Follower *Follower_Create(VecFx32 *p, int q) {
    Ov007Follower *follower = MenuMem_Alloc(0, sizeof(Ov007Follower));
    Follower_Clear(follower);
    follower->target = p;
    if (q == 0x1000)
        follower->invMass = 0x1000;
    else
        follower->invMass = FX_Inv(q);
    return follower;
}
