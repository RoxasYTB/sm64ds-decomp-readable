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

    virtual void  v_destroy();
    virtual void* v_allocate(u32 size, int align);
    virtual void  v_deallocate(void* ptr);
    virtual void  v_deallocate_all();
    virtual bool  v_intact();
    virtual void  v_rescue();
    virtual u32   v_reallocate(void* ptr, u32 size);
    virtual u32   v_sizeof(void* ptr);
    virtual u32   v_max_allocation_unit_size();
    virtual u32   v_max_allocatable_size();
    virtual u32   v_memory_left();
    virtual u32   v_set_node_id(u32 id);
    virtual u32   v_get_node_id();
    virtual u32   v_resize_to_fit();
};
}

typedef mHeap::ExpHeap_t ExpandingHeap;

#endif
