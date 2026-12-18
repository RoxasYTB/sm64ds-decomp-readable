//cpp
/* CP15 coprocessor primitives, from CP15_EnableMPUGetPrev up to AtomicSwap.
 * Second CP15 run: three unnamed p15 primitives plus the two MPU region-7
 * methods, not contiguous with the CP15.cpp body (DC_StoreAll). The cstd tail
 * run begins at AtomicSwap, so this run is its own file. */
// The three primitives have no caller and no recovered SDK names; they are
// named for what their body does. Every body is asm: mrc/mcr p15 is
// unreachable from C, so the asm is the faithful source.
#include "types.h"

extern "C" {
// HAND-ASM PRIMITIVE: CP15 control-register primitive; mrc/mcr p15 are
// unreachable from C, so the asm block is the source.
/* Set the protection-unit enable bit (c1 bit 0) and return its previous value;
 * the `mov r0, #0` entry 8 bytes in clears it instead. Nothing calls either. */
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

// HAND-ASM PRIMITIVE: CP15 cache primitive; mrc p15 is unreachable from C, so
// the asm block is the source.
/* An mrc on the c7,c10,1 (clean D-cache line) encoding. No caller. */
asm void CP15_MrcCleanDCacheLine(void) { mrc p15, 0, r0, c7, c10, 1; bx lr }

// HAND-ASM PRIMITIVE: CP15 cache primitive; mrc p15 is unreachable from C, so
// the asm block is the source.
/* An mrc on the c7,c6,1 (invalidate D-cache line) encoding. No caller. */
asm void CP15_MrcInvalidateDCacheLine(void) { mrc p15, 0, r0, c7, c6, 1; bx lr }
}

#pragma push
#pragma defer_codegen off
/* Read back MPU data region 7 (c6,c7).
 * HAND-ASM PRIMITIVE: mrc p15 is unreachable from C, so the asm block is the
 * source. */
namespace CP15 {

unsigned int MPUGetDataRegion7(void)
{
    unsigned int v;
    asm { mrc p15,0,v,c6,c7,0 }
    return v;
}

}
#pragma pop

#pragma push
#pragma defer_codegen off
/* Write MPU data region 7 (c6,c7).
 * HAND-ASM PRIMITIVE: mcr p15 is unreachable from C, so the asm block is the
 * source. */
namespace CP15 {

void MPUDataRegion7(unsigned int x)
{
    asm { mcr p15,0,x,c6,c7,0 }
}

}
#pragma pop
