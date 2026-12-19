#include "base_types.h"

extern "C" {
asm int CP15_EnableMPUGetPrev(void) {
    mov r0, #1
    b lbl
    mov r0, #0
    b lbl
lbl:
    mrc p15, 0, r1, c1, c0, 0
    and r2, r1, #1
    tst r0, r0
    biceq r1, r1, #1
    orrne r1, r1, #1
    mcr p15, 0, r1, c1, c0, 0
    mov r0, r2
    bx lr
}

asm void CP15_MrcCleanDCacheLine(void) { mrc p15, 0, r0, c7, c10, 1; bx lr }

asm void CP15_MrcInvalidateDCacheLine(void) { mrc p15, 0, r0, c7, c6, 1; bx lr }
}

#pragma push
#pragma defer_codegen off

namespace CP15 {
unsigned int get_mpu_data_region7(void)
{
    unsigned int reg_value;
    asm { mrc p15,0,reg_value,c6,c7,0 }
    return reg_value;
}
}
#pragma pop

#pragma push
#pragma defer_codegen off

namespace CP15 {
void set_mpu_data_region7(unsigned int x)
{
    asm { mcr p15,0,x,c6,c7,0 }
}
}
#pragma pop
