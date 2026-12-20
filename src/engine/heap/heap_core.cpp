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

inline void* operator new(size_t, void* p)
{
    return p;
}

u8 Memory::heap_damaged;

extern "C" {
mHeap::Heap_t* g_game_heap;
u32 g_root_arena_id;
}

HeapBase* Memory::root_heap_ptr;
HeapBase* Memory::default_heap_ptr;
HeapBase* Memory::saved_default_heap_ptr;

extern "C" {
unsigned int OS_GetArenaLo(s32 arena);
unsigned int OS_GetArenaHi(s32 arena);
void* OS_InitAlloc(s32 arena, void* lo, void* hi, int max_heaps);
void OS_SetArenaLo(s32 arena, unsigned int lo);
void* OS_AllocFromArenaLo(s32 arena, unsigned int size, unsigned int align);
}

void* default_heap_allocate(u32 size)
{
    return Memory::default_heap_ptr->allocate(size);
}

void default_heap_deallocate(void* ptr)
{
    Memory::default_heap_ptr->do_deallocate(ptr);
}

void* operator new(size_t size)
{
    return default_heap_allocate(size);
}

void* operator new[](size_t size)
{
    return default_heap_allocate(size);
}

void operator delete(void* ptr) throw()
{
    default_heap_deallocate(ptr);
}

void operator delete[](void* ptr) throw()
{
    default_heap_deallocate(ptr);
}

namespace mHeap {
Heap_t* Heap_t::setup_root_heap()
{
    int lo = OS_GetArenaLo(g_root_arena_id);
    int hi = OS_GetArenaHi(g_root_arena_id);

    lo = (int)OS_InitAlloc(g_root_arena_id, (void*)lo, (void*)hi, 4);
    OS_SetArenaLo(g_root_arena_id, lo);

    int top = OS_GetArenaHi(g_root_arena_id);
    int sz = top - ((lo + ROOT_HEAP_ALIGN_MASK) & ~ROOT_HEAP_ALIGN_MASK);

    void* mem = OS_AllocFromArenaLo(g_root_arena_id, sz, ROOT_HEAP_ALIGN);

    if (mem != 0) {
        HeapBase* heap = create_root_heap(mem, sz);
        if (heap != 0) {
            Memory::root_heap_ptr = heap;
            Memory::default_heap_ptr = heap;
        }
        return heap;
    }
    return 0;
}

void Heap_t::initialize_root_heap()
{
    g_root_arena_id = 0;
    setup_root_heap();
}

Heap_t::Heap_t(void* start, u32 size, Heap_t* root)
    : heapStart(start)
    , heap_size(size)
    , parent_heap(root)
    , flags(0)
{
    flags = HEAP_FLAG_FAIL_FAST;
}

ExpHeap_t::ExpHeap_t(void* start, u32 size, Heap_t* root, NNSFndHeapHandle allocator_)
    : Heap_t(start, size, root)
    , allocator(allocator_)
{ }

SolidHeap_t::SolidHeap_t(void* start, u32 size, Heap_t* root, NNSFndHeapHandle allocator_)
    : Heap_t(start, size, root)
    , allocator(allocator_)
{ }

Heap_t::~Heap_t()
{ }

ExpHeap_t::~ExpHeap_t()
{ }

SolidHeap_t::~SolidHeap_t()
{ }

Heap_t* Heap_t::create_root_heap(void* mem, u32 size)
{
    ExpandableHeap* heap = (ExpandableHeap*)mem;

    heap->heapStart = heap + 1;
    heap->allocator = NNS_FndCreateExpHeapEx(heap->heapStart, size - HEAP_HEADER_SIZE, HEAP_FND_OPTIONS);
    if (heap->allocator != 0) {
        heap->heap_size = size - HEAP_HEADER_SIZE;
        new (heap) ExpHeap_t(heap->heapStart, heap->heap_size, 0, heap->allocator);
        return heap;
    }

    heap->heap_size = 0;
    return 0;
}

Heap_t* Heap_t::create_expanding_heap(u32 size, Heap_t* root, int align)
{
    HeapBase* parent = root;
    if (root == 0)
        parent = Memory::default_heap_ptr;

    ExpandableHeap* heap = (ExpandableHeap*)parent->allocate(size + HEAP_HEADER_SIZE, align);
    if (heap != 0) {
        heap->heapStart = heap + 1;
        heap->allocator = NNS_FndCreateExpHeapEx(heap->heapStart, size, HEAP_FND_OPTIONS);
        if (heap->allocator == 0) {
            parent->deallocate(heap);
            heap = 0;
        } else {
            heap->heap_size = size;
            new (heap) ExpHeap_t(heap->heapStart, heap->heap_size, parent, heap->allocator);
        }
    }
    return heap;
}

Heap_t* Heap_t::create_solid_heap(u32 size, Heap_t* root, int align)
{
    HeapBase* parent = root;
    if (root == 0)
        parent = Memory::default_heap_ptr;

    FixedHeap* heap = (FixedHeap*)parent->allocate(size + HEAP_HEADER_SIZE, align);
    if (heap != 0) {
        heap->heapStart = heap + 1;
        heap->allocator = NNS_FndCreateFrmHeapEx(heap->heapStart, size, HEAP_FND_OPTIONS);
        if (heap->allocator == 0) {
            parent->deallocate(heap);
            heap = 0;
        } else {
            heap->heap_size = size;
            new (heap) SolidHeap_t(heap->heapStart, heap->heap_size, parent, heap->allocator);
        }
    }
    return heap;
}

void Heap_t::destroy()
{
    v_destroy();

    heapStart = 0;
    heap_size = 0;

    HeapBase* parent = parent_heap;
    if (parent == 0)
        return;

    parent->deallocate(this);
    parent_heap = 0;
}

void Heap_t::do_destroy()
{
    destroy();
}

void ExpHeap_t::v_destroy()
{
    NNS_FndDestroyExpHeap(allocator);
    allocator = 0;
}

void SolidHeap_t::v_destroy()
{
    NNS_FndDestroyFrmHeap(allocator);
    allocator = 0;
}

void* Heap_t::allocate(u32 size, int align)
{
    void* block = v_allocate(size, align);
    if (block == 0 && (flags & HEAP_FLAG_FAIL_FAST))
        OS_Terminate();
    return block;
}

void* ExpHeap_t::v_allocate(u32 size, int align)
{
    return NNS_FndAllocFromExpHeapEx(allocator, size, align);
}

void* SolidHeap_t::v_allocate(u32 size, int align)
{
    return NNS_FndAllocFromFrmHeapEx(allocator, size, align);
}

bool Heap_t::intact()
{
    bool intact_value = v_intact();
    if (intact_value)
        return intact_value;

    if (!Memory::heap_damaged)
        Memory::heap_damaged = 1;
    return intact_value;
}

bool ExpHeap_t::v_intact()
{
    return 1;
}

bool SolidHeap_t::v_intact()
{
    return 1;
}

void Heap_t::rescue()
{
    v_rescue();
}

void ExpHeap_t::v_rescue()
{ }

void SolidHeap_t::v_rescue()
{ }

u32 Heap_t::max_allocation_unit_size()
{
    return v_max_allocation_unit_size();
}

u32 ExpHeap_t::v_max_allocation_unit_size()
{
    return NNS_FndGetAllocatableSizeForExpHeapEx(allocator, HEAP_DEFAULT_ALIGN);
}

u32 SolidHeap_t::v_max_allocation_unit_size()
{
    return NNS_FndGetAllocatableSizeForFrmHeapEx(allocator, HEAP_DEFAULT_ALIGN);
}

u32 ExpHeap_t::v_max_allocatable_size()
{
    return NNS_FndGetAllocatableSizeForExpHeapEx(allocator, HEAP_DEFAULT_ALIGN);
}

u32 SolidHeap_t::v_max_allocatable_size()
{
    return NNS_FndGetAllocatableSizeForFrmHeapEx(allocator, HEAP_DEFAULT_ALIGN);
}

u32 ExpHeap_t::v_memory_left()
{
    return NNS_FndGetTotalFreeSizeForExpHeap(allocator);
}

u32 SolidHeap_t::v_memory_left()
{
    return NNS_FndGetAllocatableSizeForFrmHeapEx(allocator, HEAP_DEFAULT_ALIGN);
}

u32 Heap_t::reallocate(void* ptr, u32 size)
{
    return v_reallocate(ptr, size);
}

u32 ExpHeap_t::v_reallocate(void* ptr, u32 size)
{
    return NNS_FndResizeForMBlockExpHeap(allocator, ptr, size);
}

u32 SolidHeap_t::v_reallocate(void* ptr, u32 size)
{
    return NNS_FndResizeForMBlockFrmHeap(allocator, ptr, size);
}

void Heap_t::deallocate(void* ptr)
{
    v_deallocate(ptr);
}

void ExpHeap_t::v_deallocate(void* ptr)
{
    if (!ptr)
        return;

    NNS_FndFreeToExpHeap(allocator, ptr);
}

void SolidHeap_t::v_deallocate(void* ptr)
{
    if (ptr == 0)
        return;
    OS_Terminate();
}
}

void free_visited_block(void* memBlock, NNSFndHeapHandle heap, u32 userParam)
{
    NNS_FndFreeToExpHeap(heap, memBlock);
}

namespace mHeap {
void ExpHeap_t::v_deallocate_all()
{
    NNS_FndVisitAllocatedForExpHeap(allocator, free_visited_block, 0);
}

void SolidHeap_t::v_deallocate_all()
{
    NNS_FndFreeToFrmHeap(allocator, NNS_FND_FRMHEAP_FREE_ALL);
}

int Heap_t::size_of_block(void* ptr)
{
    int size = v_sizeof(ptr);
    if (size == -1 && (flags & HEAP_FLAG_FAIL_FAST))
        OS_Terminate();
    return size;
}

u32 ExpHeap_t::v_sizeof(void* ptr)
{
    return NNS_FndGetSizeForMBlockExpHeap(ptr);
}

u32 SolidHeap_t::v_sizeof(void* ptr)
{
    OS_Terminate();
    return -1;
}

void Heap_t::set_node_id(u32 id)
{
    v_set_node_id(id);
}

u32 ExpHeap_t::v_set_node_id(u32 id)
{
    return NNS_FndSetGroupIDForExpHeap(allocator, id);
}

u32 SolidHeap_t::v_set_node_id(u32 id)
{
    return 0;
}

u32 ExpHeap_t::v_get_node_id()
{
    return NNS_FndGetGroupIDForExpHeap(allocator);
}

u32 SolidHeap_t::v_get_node_id()
{
    return 0;
}

u32 Heap_t::resize_to_fit()
{
    u32 shrunk = v_resize_to_fit();
    if (!shrunk) {
        if (flags & HEAP_FLAG_FAIL_FAST) {
            rescue();
            OS_Terminate();
        }
    }
    return shrunk;
}

u32 ExpHeap_t::v_resize_to_fit()
{
    return 0;
}

u32 SolidHeap_t::v_resize_to_fit()
{
    u32 used = NNS_FndAdjustFrmHeap(allocator);
    if (!used)
        return 0;

    u32 total = used + HEAP_HEADER_SIZE;
    if (!parent_heap->reallocate(this, total))
        return 0;

    heap_size = used;
    return total;
}

Heap_t* Heap_t::set_default()
{
    HeapBase* previous = Memory::default_heap_ptr;
    Memory::default_heap_ptr = this;
    return previous;
}

void* Heap_t::setup_solid_heap_as_default(u32 size, Heap_t* root, int align)
{
    HeapBase* heap = create_solid_heap(size, root, align);
    if (!heap)
        return 0;

    Memory::saved_default_heap_ptr = Memory::default_heap_ptr;
    heap->set_default();
    return heap;
}

void* Heap_t::initialize_solid_heap_as_default(u32 size, Heap_t* root, int align)
{
    return setup_solid_heap_as_default(size, root, align);
}

void Heap_t::restore_from_temporary()
{
    Memory::saved_default_heap_ptr->set_default();
    Memory::saved_default_heap_ptr = 0;
}

void* Heap_t::do_allocate(u32 size, int align)
{
    return allocate(size, align);
}

void* Heap_t::allocate(u32 size)
{
    return allocate(size, HEAP_DEFAULT_ALIGN);
}

void Heap_t::do_deallocate(void* ptr)
{
    deallocate(ptr);
}

int Heap_t::do_size_of(void* ptr)
{
    return size_of_block(ptr);
}

void Heap_t::initialize_game_heap(u32 size, Heap_t* root)
{
    g_game_heap = create_expanding_heap(size, root, HEAP_DEFAULT_ALIGN);
}
}

namespace Memory {
void* allocate(u32 size, int align, HeapBase* heap)
{
    if (!heap)
        heap = default_heap_ptr;
    return heap->allocate(size, align);
}

void deallocate(void* ptr, HeapBase* heap)
{
    if (!heap)
        heap = default_heap_ptr;
    heap->deallocate(ptr);
}

void* allocate(u32 size, int align)
{
    return allocate(size, align, 0);
}

void* allocate(u32 size)
{
    return allocate(size, HEAP_DEFAULT_ALIGN, 0);
}

void deallocate(void* ptr)
{
    deallocate(ptr, 0);
}
}

struct VecOff {
    int x, y, z;
    VecOff(int px, int py, int pz)
    {
        x = px;
        y = py;
        z = pz;
    }
    ~VecOff();
};
typedef char VecOffSizeMustBe0xc[sizeof(VecOff) == 0xc ? 1 : -1];

VecOff g_zero_vector3(0, 0, 0);
