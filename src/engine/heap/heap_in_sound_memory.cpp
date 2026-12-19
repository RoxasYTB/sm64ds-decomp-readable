#include "engine/heap/heap_core.h"

extern "C" int Link_IsNotHost(void);
extern void *Sound_AllocFreeHeap(int *size);
extern mHeap::Heap_t *gSoundMemoryHeap;

void *CreateHeapInSoundMemory(void) {
    int size;
    if (Link_IsNotHost()) {
        gSoundMemoryHeap = mHeap::Heap_t::CreateRootHeap(Sound_AllocFreeHeap(&size), size);
    }
    return gSoundMemoryHeap;
}
