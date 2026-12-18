//cpp
#include "Heap.h"

extern "C" {

/* CreateOverlayGapHeap -- create the root heap over the memory between the end of
 * overlay 75 (OV075_BSS_END) and the start of overlay 100 (OV100_TEXT_START), store
 * it in gOverlayGapHeap and return it, like CreateHeapInSoundMemory. Both callers
 * (LoadMultiBootResources in d_s_mb.cpp and dScDSMT_c's result-6 path) use the
 * returned heap, then load overlays 100 and 102; ov062/063/065 run past the heap's
 * start and so cannot be resident beside it. Both bounds are linker-defined in dsd's
 * generated arm9.lcf, like OVERLAY_<n>_ID. The ROM's relocations for the two words
 * are ambiguous (config/arm9/relocs.txt lists overlays(62,65) and overlays(6,100)),
 * and the names dsd invents for them are `ambiguous` placeholders.
 * local extern: linker-defined symbols; no header declares them. */
extern char OV075_BSS_END;
extern char OV100_TEXT_START;

void *CreateOverlayGapHeap(void) {
    gOverlayGapHeap =
        mHeap::Heap_t::CreateRootHeap(&OV075_BSS_END, &OV100_TEXT_START - &OV075_BSS_END);
    return gOverlayGapHeap;
}

/* Destroy the overlay-gap heap CreateOverlayGapHeap made and forget it. */
void DestroyOverlayGapHeap(void) {
    gOverlayGapHeap->Destroy();
    gOverlayGapHeap = 0;
}
}
