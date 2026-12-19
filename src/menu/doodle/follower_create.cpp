#include "menu/doodle/spring.h"
#include "nitro/fx/fx_coprocessor.h"
#include "menu/core/menu_memory.h"
#include "menu/doodle/doodle.h"

Ov007Follower *Follower_Create(VecFx32 *target, int mass) {
    Ov007Follower *follower = (Ov007Follower *)MenuMem_Alloc(0, sizeof(Ov007Follower));
    Follower_Clear(follower);
    follower->target = target;
    if (mass == FX32_ONE)
        follower->invMass = FX32_ONE;
    else
        follower->invMass = FX_Inv(mass);
    return follower;
}
