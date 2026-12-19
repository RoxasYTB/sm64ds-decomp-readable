#include "Ov007Spring.h"
#include "nitro/mi/memory.h"
#include "Ov007MenuMem.h"
#include "dsmt/picker.h"

Ov007Link *Link_Create(void) {
    Ov007Link *link = (Ov007Link *)MenuMem_Alloc(0, sizeof(Ov007Link));
    Link_Clear(link);
    return link;
}

#pragma long_calls on
void Link_Free(void *block) {
    MenuMem_Free(block);
}
#pragma long_calls off

void Link_Clear(void *link) {
    volatile int li = 0;
    MI_CpuFill32(link, li, sizeof(Ov007Link));
}
