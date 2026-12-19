#include "nitro/mi/mi_atomic_swap.h"

asm u32 MI_SwapWord(u32 setData, volatile u32 *destp)
{
    swp r0, r0, [r1]
    bx lr
}
