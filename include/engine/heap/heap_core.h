#ifndef HEAP_H
#define HEAP_H
#include "base_types.h"

namespace mHeap {
struct Heap_t {
    void* heapStart;                

    u32   heap_size;                 

    Heap_t* parent_heap;             

    u32 flags;                      

    Heap_t(void* start, u32 size, Heap_t* root);
    virtual ~Heap_t();

    virtual void  v_destroy() = 0;
    virtual void* v_allocate(u32 size, int align) = 0;
    virtual void  v_deallocate(void* ptr) = 0;
    virtual void  v_deallocate_all() = 0;
    virtual bool  v_intact() = 0;
    virtual void  v_rescue() = 0;
    virtual u32   v_reallocate(void* ptr, u32 size) = 0; 

    virtual u32   v_sizeof(void* ptr) = 0;
    virtual u32   v_max_allocation_unit_size() = 0;
    virtual u32   v_max_allocatable_size() = 0;
    virtual u32   v_memory_left() = 0;
    virtual u32   v_set_node_id(u32 id) = 0;
    virtual u32   v_get_node_id() = 0;
    virtual u32   v_resize_to_fit() = 0;

    void* allocate(u32 size);
    void *allocate(u32 size, int align);
    void  deallocate(void* ptr);
    u32   reallocate(void* ptr, u32 size);
    int Sizeof(void *ptr);
    void  destroy();
    bool  Intact();
    void  rescue();
    u32   max_allocation_unit_size();
    void  set_node_id(u32 id);
    u32 resize_to_fit();
    Heap_t* SetDefault();                    

    void  _Destroy();
    void* _Allocate(u32 size, int align);
    void  _Deallocate(void* ptr);
    int   _Sizeof(void* ptr);

    static Heap_t* setup_root_heap();
    static void    initialize_root_heap();
    static Heap_t* create_root_heap(void* mem, u32 size);
    static Heap_t* create_solid_heap(u32 size, Heap_t* root, int align);
    static Heap_t* create_expanding_heap(u32 size, Heap_t* root, int align);
    static void    initialize_game_heap(u32 size, Heap_t* root);
    static void*   setup_solid_heap_as_default(u32 size, Heap_t* root, int align);
    static void*   initialize_solid_heap_as_default(u32 size, Heap_t* root, int align);
    static void  restore_from_temporary();
};
}

typedef mHeap::Heap_t Heap;

extern "C" mHeap::Heap_t *g_overlay_gap_heap;

#endif
