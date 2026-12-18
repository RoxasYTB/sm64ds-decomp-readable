//cpp
#include "Heap.h"

extern "C" int Link_IsNotHost(void);
extern void *Sound_AllocFreeHeap(int *size);
extern mHeap::Heap_t *gSoundMemoryHeap;
/* Unless this console is the host (Link_IsNotHost), make gSoundMemoryHeap a
   root heap on the block Sound_AllocFreeHeap takes from the sound heap
   sSndHeap, its size in size. Return gSoundMemoryHeap either way.
   dScMb_c makes it the default heap while it loads archive 7. */
void *CreateHeapInSoundMemory(void) {
    int size;
    if (Link_IsNotHost()) {
        gSoundMemoryHeap = mHeap::Heap_t::CreateRootHeap(Sound_AllocFreeHeap(&size), size);
    }
    return gSoundMemoryHeap;
}
