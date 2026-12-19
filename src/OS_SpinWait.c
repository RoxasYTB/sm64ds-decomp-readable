#include "nitro/os/system.h"

asm void OS_SpinWait(u32 cycles)
{
L0:
    subs r0, r0, #4;
    bhs L0;
    bx lr
}
