#include "engine/heap/heap_core.h"
#include "game/game_decls.h"
#include "engine/heap/heap_frame.h"
#include "engine/heap/heap_expanding.h"
#include "nnsys/fnd/nns_foundation.h"
#include "engine/heap/memory_api.h"

#define HEAP_FLAG_FAIL_FAST   0x4000
#define HEAP_HEADER_SIZE      0x18
#define HEAP_FND_OPTIONS      3
#define HEAP_DEFAULT_ALIGN    4
#define ROOT_HEAP_ALIGN       0x20
#define ROOT_HEAP_ALIGN_MASK  (ROOT_HEAP_ALIGN - 1)

inline void* operator new(size_t, void* p) { return p; }

u8 Memory::heapDamaged;

extern "C" {
mHeap::Heap_t *GAME_HEAP_PTR;
u32 ROOT_HEAP_ARENA_ID;
}

Heap *Memory::rootHeapPtr;
Heap *Memory::defaultHeapPtr;
Heap *Memory::tmpHeapPtr;

extern "C" {
unsigned int OS_GetArenaLo(s32 arena);
unsigned int OS_GetArenaHi(s32 arena);
void *OS_InitAlloc(s32 arena, void *lo, void *hi, int maxHeaps);
void OS_SetArenaLo(s32 arena, unsigned int lo);
void *OS_AllocFromArenaLo(s32 arena, unsigned int size, unsigned int align);
}

void *DefaultHeap_Allocate(u32 size) {
    return Memory::defaultHeapPtr->Allocate(size);
}

void DefaultHeap_Deallocate(void *ptr) {
    Memory::defaultHeapPtr->_Deallocate(ptr);
}

void *operator new(size_t size) {
    return DefaultHeap_Allocate(size);
}

void *operator new[](size_t size) {
    return DefaultHeap_Allocate(size);
}

void operator delete(void *ptr) throw() {
    DefaultHeap_Deallocate(ptr);
}

void operator delete[](void *ptr) throw() {
    DefaultHeap_Deallocate(ptr);
}

namespace mHeap {
Heap_t* Heap_t::SetupRootHeap()
{
    int lo = OS_GetArenaLo(ROOT_HEAP_ARENA_ID);
    int hi = OS_GetArenaHi(ROOT_HEAP_ARENA_ID);

    lo = (int)OS_InitAlloc(ROOT_HEAP_ARENA_ID, (void *)lo, (void *)hi, 4);
    OS_SetArenaLo(ROOT_HEAP_ARENA_ID, lo);

    int top = OS_GetArenaHi(ROOT_HEAP_ARENA_ID);
    int sz = top - ((lo + ROOT_HEAP_ALIGN_MASK) & ~ROOT_HEAP_ALIGN_MASK);

    void *mem = OS_AllocFromArenaLo(ROOT_HEAP_ARENA_ID, sz, ROOT_HEAP_ALIGN);

    if (mem != 0) {
        Heap* heap = CreateRootHeap(mem, sz);
        if (heap != 0)
        {
            Memory::rootHeapPtr = heap;
            Memory::defaultHeapPtr = heap;
        }
        return heap;
    }
    return 0;
}

void Heap_t::InitializeRootHeap()
{
    ROOT_HEAP_ARENA_ID = 0;
    SetupRootHeap();
}

Heap_t::Heap_t(void* start, u32 size, Heap_t* root)
    : heapStart(start), heapSize(size), parentHeap(root), flags(0)
{
    flags = HEAP_FLAG_FAIL_FAST;
}

ExpHeap_t::ExpHeap_t(void *start, u32 size, Heap_t *root, NNSFndHeapHandle allocator_)
    : Heap_t(start, size, root), allocator(allocator_) {}

SolidHeap_t::SolidHeap_t(void *start, u32 size, Heap_t *root, NNSFndHeapHandle allocator_)
    : Heap_t(start, size, root), allocator(allocator_) {}

Heap_t::~Heap_t()
{
}

ExpHeap_t::~ExpHeap_t()
{
}

SolidHeap_t::~SolidHeap_t()
{
}

Heap_t* Heap_t::CreateRootHeap(void* mem, u32 size)
{
    ExpandingHeap* heap = (ExpandingHeap*)mem;

    heap->heapStart = heap + 1;
    heap->allocator = NNS_FndCreateExpHeapEx(heap->heapStart, size - HEAP_HEADER_SIZE, HEAP_FND_OPTIONS);
    if (heap->allocator != 0)
    {
        heap->heapSize = size - HEAP_HEADER_SIZE;
        new (heap) ExpHeap_t(heap->heapStart, heap->heapSize, 0, heap->allocator);
        return heap;
    }

    heap->heapSize = 0;
    return 0;
}

Heap_t* Heap_t::CreateExpandingHeap(u32 size, Heap_t* root, int align)
{
    Heap* parent = root;
    if (root == 0)
        parent = Memory::defaultHeapPtr;

    ExpandingHeap* heap = (ExpandingHeap*)parent->Allocate(size + HEAP_HEADER_SIZE, align);
    if (heap != 0)
    {
        heap->heapStart = heap + 1;
        heap->allocator = NNS_FndCreateExpHeapEx(heap->heapStart, size, HEAP_FND_OPTIONS);
        if (heap->allocator == 0)
        {
            parent->Deallocate(heap);
            heap = 0;
        }
        else
        {
            heap->heapSize = size;
            new (heap) ExpHeap_t(heap->heapStart, heap->heapSize, parent, heap->allocator);
        }
    }
    return heap;
}

Heap_t* Heap_t::CreateSolidHeap(u32 size, Heap_t* root, int align)
{
    Heap* parent = root;
    if (root == 0)
        parent = Memory::defaultHeapPtr;

    SolidHeap* heap = (SolidHeap*)parent->Allocate(size + HEAP_HEADER_SIZE, align);
    if (heap != 0)
    {
        heap->heapStart = heap + 1;
        heap->allocator = NNS_FndCreateFrmHeapEx(heap->heapStart, size, HEAP_FND_OPTIONS);
        if (heap->allocator == 0)
        {
            parent->Deallocate(heap);
            heap = 0;
        }
        else
        {
            heap->heapSize = size;
            new (heap) SolidHeap_t(heap->heapStart, heap->heapSize, parent, heap->allocator);
        }
    }
    return heap;
}

void Heap_t::Destroy()
{
    VDestroy();

    heapStart = 0;
    heapSize = 0;

    Heap* parent = parentHeap;
    if (parent == 0)
        return;

    parent->Deallocate(this);
    parentHeap = 0;
}

void Heap_t::_Destroy()
{
    Destroy();
}

void ExpHeap_t::VDestroy()
{
    NNS_FndDestroyExpHeap(allocator);
    allocator = 0;
}

void SolidHeap_t::VDestroy()
{
    NNS_FndDestroyFrmHeap(allocator);
    allocator = 0;
}

void* Heap_t::Allocate(u32 size, int align)
{
    void* block = VAllocate(size, align);
    if (block == 0 && (flags & HEAP_FLAG_FAIL_FAST))
        OS_Terminate();
    return block;
}

void* ExpHeap_t::VAllocate(u32 size, int align)
{
    return NNS_FndAllocFromExpHeapEx(allocator, size, align);
}

void* SolidHeap_t::VAllocate(u32 size, int align)
{
    return NNS_FndAllocFromFrmHeapEx(allocator, size, align);
}

bool Heap_t::Intact()
{
    bool intact = VIntact();
    if (intact)
        return intact;

    if (!Memory::heapDamaged)
        Memory::heapDamaged = 1;
    return intact;
}

bool ExpHeap_t::VIntact()
{
    return 1;
}

bool SolidHeap_t::VIntact()
{
    return 1;
}

void Heap_t::Rescue()
{
    VRescue();
}

void ExpHeap_t::VRescue()
{
}

void SolidHeap_t::VRescue()
{
}

u32 Heap_t::MaxAllocationUnitSize()
{
    return VMaxAllocationUnitSize();
}

u32 ExpHeap_t::VMaxAllocationUnitSize()
{
    return NNS_FndGetAllocatableSizeForExpHeapEx(allocator, HEAP_DEFAULT_ALIGN);
}

u32 SolidHeap_t::VMaxAllocationUnitSize()
{
    return NNS_FndGetAllocatableSizeForFrmHeapEx(allocator, HEAP_DEFAULT_ALIGN);
}

u32 ExpHeap_t::VMaxAllocatableSize()
{
    return NNS_FndGetAllocatableSizeForExpHeapEx(allocator, HEAP_DEFAULT_ALIGN);
}

u32 SolidHeap_t::VMaxAllocatableSize()
{
    return NNS_FndGetAllocatableSizeForFrmHeapEx(allocator, HEAP_DEFAULT_ALIGN);
}

u32 ExpHeap_t::VMemoryLeft()
{
    return NNS_FndGetTotalFreeSizeForExpHeap(allocator);
}

u32 SolidHeap_t::VMemoryLeft()
{
    return NNS_FndGetAllocatableSizeForFrmHeapEx(allocator, HEAP_DEFAULT_ALIGN);
}

u32 Heap_t::Reallocate(void* ptr, u32 size)
{
    return VReallocate(ptr, size);
}

u32 ExpHeap_t::VReallocate(void* ptr, u32 size)
{
    return NNS_FndResizeForMBlockExpHeap(allocator, ptr, size);
}

u32 SolidHeap_t::VReallocate(void* ptr, u32 size)
{
    return NNS_FndResizeForMBlockFrmHeap(allocator, ptr, size);
}

void Heap_t::Deallocate(void* ptr)
{
    VDeallocate(ptr);
}

void ExpHeap_t::VDeallocate(void* ptr)
{
    if (!ptr)
        return;

    NNS_FndFreeToExpHeap(allocator, ptr);
}

void SolidHeap_t::VDeallocate(void* ptr)
{
    if (ptr == 0)
        return;
    OS_Terminate();
}
}

void FreeVisitedBlock(void *memBlock, NNSFndHeapHandle heap, u32 userParam) {
    NNS_FndFreeToExpHeap(heap, memBlock);
}

namespace mHeap {
void ExpHeap_t::VDeallocateAll()
{
    NNS_FndVisitAllocatedForExpHeap(allocator, FreeVisitedBlock, 0);
}

void SolidHeap_t::VDeallocateAll()
{
    NNS_FndFreeToFrmHeap(allocator, NNS_FND_FRMHEAP_FREE_ALL);
}

int Heap_t::Sizeof(void* ptr)
{
    int size = VSizeof(ptr);
    if (size == -1 && (flags & HEAP_FLAG_FAIL_FAST))
        OS_Terminate();
    return size;
}

u32 ExpHeap_t::VSizeof(void* ptr)
{
    return NNS_FndGetSizeForMBlockExpHeap(ptr);
}

u32 SolidHeap_t::VSizeof(void* ptr)
{
    OS_Terminate();
    return -1;
}

void Heap_t::SetNodeID(u32 id)
{
    VSetNodeID(id);
}

u32 ExpHeap_t::VSetNodeID(u32 id)
{
    return NNS_FndSetGroupIDForExpHeap(allocator, id);
}

u32 SolidHeap_t::VSetNodeID(u32 id)
{
    return 0;
}

u32 ExpHeap_t::VGetNodeID()
{
    return NNS_FndGetGroupIDForExpHeap(allocator);
}

u32 SolidHeap_t::VGetNodeID()
{
    return 0;
}

u32 Heap_t::ResizeToFit()
{
    u32 shrunk = VResizeToFit();
    if (!shrunk)
    {
        if (flags & HEAP_FLAG_FAIL_FAST)
        {
            Rescue();
            OS_Terminate();
        }
    }
    return shrunk;
}

u32 ExpHeap_t::VResizeToFit()
{
    return 0;
}

u32 SolidHeap_t::VResizeToFit()
{
    u32 used = NNS_FndAdjustFrmHeap(allocator);
    if (!used)
        return 0;

    u32 total = used + HEAP_HEADER_SIZE;
    if (!parentHeap->Reallocate(this, total))
        return 0;

    heapSize = used;
    return total;
}

Heap_t* Heap_t::SetDefault()
{
    Heap* previous = Memory::defaultHeapPtr;
    Memory::defaultHeapPtr = this;
    return previous;
}

void* Heap_t::SetupSolidHeapAsDefault(u32 size, Heap_t* root, int align)
{
    Heap* heap = CreateSolidHeap(size, root, align);
    if (!heap)
        return 0;

    Memory::tmpHeapPtr = Memory::defaultHeapPtr;
    heap->SetDefault();
    return heap;
}

void* Heap_t::InitializeSolidHeapAsDefault(u32 size, Heap_t* root, int align)
{
    return SetupSolidHeapAsDefault(size, root, align);
}

void Heap_t::RestoreFromTemporary()
{
    Memory::tmpHeapPtr->SetDefault();
    Memory::tmpHeapPtr = 0;
}

void* Heap_t::_Allocate(u32 size, int align)
{
    return Allocate(size, align);
}

void* Heap_t::Allocate(u32 size)
{
    return Allocate(size, HEAP_DEFAULT_ALIGN);
}

void Heap_t::_Deallocate(void* ptr)
{
    Deallocate(ptr);
}

int Heap_t::_Sizeof(void* ptr)
{
    return Sizeof(ptr);
}

void Heap_t::InitializeGameHeap(u32 size, Heap_t* root)
{
    GAME_HEAP_PTR = CreateExpandingHeap(size, root, HEAP_DEFAULT_ALIGN);
}
}

namespace Memory {
void *Allocate(u32 size, int align, Heap *heap)
{
    if (!heap)
        heap = defaultHeapPtr;
    return heap->Allocate(size, align);
}

void Deallocate(void *ptr, Heap *heap)
{
    if (!heap)
        heap = defaultHeapPtr;
    heap->Deallocate(ptr);
}

void *Allocate(u32 size, int align)
{
    return Allocate(size, align, 0);
}

void *Allocate(u32 size)
{
    return Allocate(size, HEAP_DEFAULT_ALIGN, 0);
}

void Deallocate(void *ptr)
{
    Deallocate(ptr, 0);
}
}

struct VecOff {
    int x, y, z;
    VecOff(int px, int py, int pz) {
        x = px;
        y = py;
        z = pz;
    }
    ~VecOff();
};
typedef char VecOff_size_must_be_0xc[sizeof(VecOff) == 0xc ? 1 : -1];

VecOff gZeroVector3(0, 0, 0);
