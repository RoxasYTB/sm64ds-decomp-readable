#ifndef HEAP_H
#define HEAP_H
#include "base_types.h"

namespace mHeap {
struct Heap_t {
    void* heapStart;                

    u32   heapSize;                 

    Heap_t* parentHeap;             

    u32 flags;                      

    Heap_t(void* start, u32 size, Heap_t* root);
    virtual ~Heap_t();

    virtual void  VDestroy() = 0;
    virtual void* VAllocate(u32 size, int align) = 0;
    virtual void  VDeallocate(void* ptr) = 0;
    virtual void  VDeallocateAll() = 0;
    virtual bool  VIntact() = 0;
    virtual void  VRescue() = 0;
    virtual u32   VReallocate(void* ptr, u32 size) = 0; 

    virtual u32   VSizeof(void* ptr) = 0;
    virtual u32   VMaxAllocationUnitSize() = 0;
    virtual u32   VMaxAllocatableSize() = 0;
    virtual u32   VMemoryLeft() = 0;
    virtual u32   VSetNodeID(u32 id) = 0;
    virtual u32   VGetNodeID() = 0;
    virtual u32   VResizeToFit() = 0;

    void* Allocate(u32 size);
    void *Allocate(u32 size, int align);
    void  Deallocate(void* ptr);
    u32   Reallocate(void* ptr, u32 size);
    int Sizeof(void *ptr);
    void  Destroy();
    bool  Intact();
    void  Rescue();
    u32   MaxAllocationUnitSize();
    void  SetNodeID(u32 id);
    u32 ResizeToFit();
    Heap_t* SetDefault();                    

    void  _Destroy();
    void* _Allocate(u32 size, int align);
    void  _Deallocate(void* ptr);
    int   _Sizeof(void* ptr);

    static Heap_t* SetupRootHeap();
    static void    InitializeRootHeap();
    static Heap_t* CreateRootHeap(void* mem, u32 size);
    static Heap_t* CreateSolidHeap(u32 size, Heap_t* root, int align);
    static Heap_t* CreateExpandingHeap(u32 size, Heap_t* root, int align);
    static void    InitializeGameHeap(u32 size, Heap_t* root);
    static void*   SetupSolidHeapAsDefault(u32 size, Heap_t* root, int align);
    static void*   InitializeSolidHeapAsDefault(u32 size, Heap_t* root, int align);
    static void  RestoreFromTemporary();
};
}

typedef mHeap::Heap_t Heap;

extern "C" mHeap::Heap_t *gOverlayGapHeap;

#endif
