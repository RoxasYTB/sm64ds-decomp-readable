#include "nitro/os/os_protection_region.h"

void OS_SetProtectionRegion1(u32 x)
{
    asm { mcr p15,0,x,c6,c1,0 }
}
