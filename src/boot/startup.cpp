#include "base_types.h"
#include "engine/heap/heap_core.h"
#include "engine/heap/memory_api.h"
#include "nitro/os/os_startup.h"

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
