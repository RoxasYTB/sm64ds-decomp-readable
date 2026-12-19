#include "engine/heap/heap_core.h"

extern "C" {
extern char OV075_BSS_END;
extern char OV100_TEXT_START;

void *create_overlay_gap_heap(void) {
    g_overlay_gap_heap =
        mHeap::Heap_t::create_root_heap(&OV075_BSS_END, &OV100_TEXT_START - &OV075_BSS_END);
    return g_overlay_gap_heap;
}

void destroy_overlay_gap_heap(void) {
    g_overlay_gap_heap->destroy();
    g_overlay_gap_heap = 0;
}
}
