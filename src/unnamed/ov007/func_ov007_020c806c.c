#include "Ov007Spring.h"
#include "nitro/mi/memory.h"
#include "Ov007MenuMem.h"

extern void Link_Clear(void *c);

/* Allocates a link and clears it (Link_Clear). */
Ov007Link *Link_Create(void) {
    Ov007Link *c = MenuMem_Alloc(0, sizeof(Ov007Link));
    Link_Clear(c);
    return c;
}

/* Long-branch veneer: long_calls emits the pooled `ldr ip,[pc]; bx ip`
 * absolute tail-call; bracketed because the pragma is positional. */
#pragma long_calls on
void Link_Free(void *p) {
    MenuMem_Free(p);
}
#pragma long_calls off

void Link_Clear(void *c) {
    volatile int li = 0;
    MI_CpuFill32(c, li, 0x18);
}
