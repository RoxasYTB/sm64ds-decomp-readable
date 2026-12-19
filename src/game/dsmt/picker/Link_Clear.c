#include "Ov007Spring.h"
#include "nitro/mi/memory.h"
#include "Ov007MenuMem.h"

extern void Link_Clear(void *link);

/* Allocates a link and clears it (Link_Clear). */
Ov007Link *Link_Create(void) {
    Ov007Link *link = MenuMem_Alloc(0, sizeof(Ov007Link));
    Link_Clear(link);
    return link;
}

/* Frees a link through the menu free hook.
 * Long-branch veneer: long_calls emits the pooled `ldr ip,[pc]; bx ip`
 * absolute tail-call; bracketed because the pragma is positional. */
#pragma long_calls on
void Link_Free(void *block) {
    MenuMem_Free(block);
}
#pragma long_calls off

/* Zeroes the 0x18-byte link: no ends, no rest offset or length. */
void Link_Clear(void *link) {
    volatile int li = 0;
    MI_CpuFill32(link, li, sizeof(Ov007Link));
}
