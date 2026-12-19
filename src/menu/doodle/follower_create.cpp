#include "menu/doodle/spring.h"
#include "nitro/fx/fx_coprocessor.h"
#include "menu/core/menu_memory.h"
#include "menu/doodle/doodle.h"

Ov007Follower *follower_create(VecFx32 *target, int mass) {
    Ov007Follower *follower = (Ov007Follower *)menu_mem_alloc(0, sizeof(Ov007Follower));
    follower_clear(follower);
    follower->target = target;
    if (mass == FX32_ONE)
        follower->inv_mass = FX32_ONE;
    else
        follower->inv_mass = FX_Inv(mass);
    return follower;
}
