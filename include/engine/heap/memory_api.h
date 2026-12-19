#ifndef MEMORY_H
#define MEMORY_H
#include "base_types.h"

namespace mHeap { struct Heap_t; }
typedef mHeap::Heap_t Heap;

namespace Memory {
extern Heap *default_heap_ptr;
extern Heap *root_heap_ptr;

extern Heap *tmp_heap_ptr;

extern u8 heap_damaged;

void *allocate(u32, int, Heap *);
void *allocate(u32, int);
void *allocate(u32);
void deallocate(void *, Heap *);
void deallocate(void *);
}

#endif
