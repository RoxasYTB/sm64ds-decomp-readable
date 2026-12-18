//cpp
#include "Heap.h"

extern "C" int func_0203d974(void);
extern void *func_02011e94(int *size);
extern mHeap::Heap_t *gSoundMemoryHeap;
/* Unless this console is the host (func_0203d974), make gSoundMemoryHeap a
   root heap on the block func_02011e94 takes from the sound heap
   sSndHeap, its size in size. Return gSoundMemoryHeap either way.
   dScMb_c makes it the default heap while it loads archive 7. */
void *CreateHeapInSoundMemory(void) {
    int size;
    if (func_0203d974()) {
        gSoundMemoryHeap = mHeap::Heap_t::CreateRootHeap(func_02011e94(&size), size);
    }
    return gSoundMemoryHeap;
}
