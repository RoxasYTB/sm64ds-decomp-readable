#ifndef MEMORY_H
#define MEMORY_H
#include "base_types.h"

namespace mHeap { struct Heap_t; }
typedef mHeap::Heap_t Heap;

namespace Memory {
extern Heap *defaultHeapPtr;
extern Heap *rootHeapPtr;

extern Heap *tmpHeapPtr;

extern u8 heapDamaged;

void *Allocate(u32, int, Heap *);
void *Allocate(u32, int);
void *Allocate(u32);
void Deallocate(void *, Heap *);
void Deallocate(void *);
}

#endif
