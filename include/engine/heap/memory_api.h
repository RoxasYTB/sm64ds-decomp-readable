#ifndef MEMORY_H
#define MEMORY_H
#include "base_types.h"

namespace mHeap {
struct Heap_t;
}
typedef mHeap::Heap_t HeapBase;

namespace Memory {
extern HeapBase* default_heap_ptr;
extern HeapBase* root_heap_ptr;

extern HeapBase* saved_default_heap_ptr;

extern u8 heap_damaged;

void* allocate(u32, int, HeapBase*);
void* allocate(u32, int);
void* allocate(u32);
void deallocate(void*, HeapBase*);
void deallocate(void*);
}

#endif
