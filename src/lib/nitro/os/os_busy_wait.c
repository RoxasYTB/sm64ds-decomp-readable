#include "nitro/os/os_cpu_mode.h"

asm void OS_SpinWait(u32 cycles)
{
L0:
    subs r0, r0, #4;
    bhs L0;
    bx lr
}
