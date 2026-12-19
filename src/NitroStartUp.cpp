#include "types.h"
#include "Heap.h"
#include "Memory.h"
#include "nitro/os/init.h"

extern "C" {
extern void PutStartupNewlines(void);
extern void RegisterCardPulledOutCallback(void);

void NitroStartUp(void) {
    OS_Init();
    PutStartupNewlines();
    RegisterCardPulledOutCallback();
    mHeap::Heap_t::InitializeRootHeap();
    Memory::rootHeapPtr->SetNodeID(1);
}
}
