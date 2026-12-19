#ifndef EXPANDINGHEAP_H
#define EXPANDINGHEAP_H
#include "base_types.h"
#include "engine/heap/heap_core.h"
#include "nnsys/fnd/nns_foundation.h"

namespace mHeap {
struct ExpHeap_t : Heap_t {
    NNSFndHeapHandle allocator; 

    ExpHeap_t(void *start, u32 size, Heap_t *root, NNSFndHeapHandle allocator);

    virtual ~ExpHeap_t();

    virtual void  VDestroy();
    virtual void* VAllocate(u32 size, int align);
    virtual void  VDeallocate(void* ptr);
    virtual void  VDeallocateAll();
    virtual bool  VIntact();
    virtual void  VRescue();
    virtual u32   VReallocate(void* ptr, u32 size);
    virtual u32   VSizeof(void* ptr);
    virtual u32   VMaxAllocationUnitSize();
    virtual u32   VMaxAllocatableSize();
    virtual u32   VMemoryLeft();
    virtual u32   VSetNodeID(u32 id);
    virtual u32   VGetNodeID();
    virtual u32   VResizeToFit();
};
}

typedef mHeap::ExpHeap_t ExpandingHeap;

#endif
