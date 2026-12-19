#include "engine/heap/heap_core.h"

extern "C" int link_is_not_host(void);
extern void* sound_alloc_free_heap(int* size);
extern mHeap::Heap_t* g_sound_memory_heap;

void* create_heap_in_sound_memory(void)
{
    int size;
    if (link_is_not_host()) {
        g_sound_memory_heap = mHeap::Heap_t::create_root_heap(sound_alloc_free_heap(&size), size);
    }
    return g_sound_memory_heap;
}
