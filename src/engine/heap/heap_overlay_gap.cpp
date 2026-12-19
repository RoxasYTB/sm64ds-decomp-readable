#include "engine/heap/heap_core.h"

extern "C" {
extern char OV075_BSS_END;
extern char OV100_TEXT_START;

void *CreateOverlayGapHeap(void) {
    gOverlayGapHeap =
        mHeap::Heap_t::CreateRootHeap(&OV075_BSS_END, &OV100_TEXT_START - &OV075_BSS_END);
    return gOverlayGapHeap;
}

void DestroyOverlayGapHeap(void) {
    gOverlayGapHeap->Destroy();
    gOverlayGapHeap = 0;
}
}
