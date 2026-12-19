#include "nnsys/fnd/nns_foundation.h"
#include "msl/msl_stdlib.h"
#include "nitro/mi/mi_memory_ops.h"

#define HEAP_OPT_SHIFT 0
#define HEAP_OPT_BITS  8

#define MIN_ALIGNMENT 4

#define NNSi_FndRoundUp(value, alignment) (((value) + (alignment - 1)) & ~(alignment - 1))
#define NNSi_FndRoundUpPtr(ptr, alignment) ((void *)NNSi_FndRoundUp(nn_si_get_u_int_ptr(ptr), alignment))
#define NNSi_FndRoundDown(value, alignment) ((value) & ~(alignment - 1))
#define NNSi_FndRoundDownPtr(ptr, alignment) ((void *)NNSi_FndRoundDown(nn_si_get_u_int_ptr(ptr), alignment))

#define NNSi_FndGetBitValue(data, st, bits) (((data) >> (st)) & ((1 << (bits)) - 1))

static inline u32 nn_si_get_u_int_ptr(const void* ptr)
{
    return (u32)ptr;
}

static inline u32 get_offset_from_ptr(const void* start, const void* end)
{
    return nn_si_get_u_int_ptr(end) - nn_si_get_u_int_ptr(start);
}

static inline void* add_u32_to_ptr(void* ptr, u32 val)
{
    return (void*)(nn_si_get_u_int_ptr(ptr) + val);
}

static inline void* sub_u32_to_ptr(void* ptr, u32 val)
{
    return (void*)(nn_si_get_u_int_ptr(ptr) - val);
}

static inline int compare_ptr(const void* a, const void* b)
{
    return (const u8*)a - (const u8*)b;
}

static inline u16 get_opt_for_heap(const NNSiFndHeapHead* p_heap_hd)
{
    return (u16)NNSi_FndGetBitValue(p_heap_hd->attribute, HEAP_OPT_SHIFT, HEAP_OPT_BITS);
}

static inline void fill_alloc_memory(NNSiFndHeapHead* p_heap_hd, void* address, u32 size)
{
    if (get_opt_for_heap(p_heap_hd) & 1) {
        volatile int fill = 0;
        MI_CpuFill32(address, fill, size);
    }
}

static inline NNSiFndFrmHeapHead* get_frm_heap_head_ptr_from_heap_head(NNSiFndHeapHead* p_h_head)
{
    return (NNSiFndFrmHeapHead*)add_u32_to_ptr(p_h_head, sizeof(NNSiFndHeapHead));
}

static inline NNSiFndHeapHead* get_heap_head_ptr_from_frm_heap_head(NNSiFndFrmHeapHead* p_frm_heap_hd)
{
    return (NNSiFndHeapHead*)sub_u32_to_ptr(p_frm_heap_hd, sizeof(NNSiFndHeapHead));
}

extern "C" NNSiFndHeapHead* init_frame_heap(void* startAddress, void* end_address, u16 optFlag)
{
    NNSiFndHeapHead* p_heap_hd = (NNSiFndHeapHead*)startAddress;
    NNSiFndFrmHeapHead* p_frm_heap_hd = get_frm_heap_head_ptr_from_heap_head(p_heap_hd);

    NNSi_FndInitHeapHead(
            p_heap_hd,
            0x46524d48,
            add_u32_to_ptr(p_frm_heap_hd, sizeof(NNSiFndFrmHeapHead)),
            end_address,
            optFlag
    );

    p_frm_heap_hd->headAllocator = p_heap_hd->heapStart;
    p_frm_heap_hd->tailAllocator = p_heap_hd->heapEnd;

    p_frm_heap_hd->pState = 0;

    return p_heap_hd;
}

void* alloc_from_head(NNSiFndFrmHeapHead* p_frm_heap_hd, u32 size, int alignment)
{
    void* new_block = NNSi_FndRoundUpPtr(p_frm_heap_hd->headAllocator, alignment);
    void* end_address = add_u32_to_ptr(new_block, size);

    if (nn_si_get_u_int_ptr(end_address) > nn_si_get_u_int_ptr(p_frm_heap_hd->tailAllocator)) {
        return 0;
    }

    fill_alloc_memory(
            get_heap_head_ptr_from_frm_heap_head(p_frm_heap_hd),
            p_frm_heap_hd->headAllocator,
            get_offset_from_ptr(p_frm_heap_hd->headAllocator, end_address)
    );

    p_frm_heap_hd->headAllocator = end_address;

    return new_block;
}

void* alloc_from_tail(NNSiFndFrmHeapHead* p_frm_heap_hd, u32 size, int alignment)
{
    void* new_block = NNSi_FndRoundDownPtr(sub_u32_to_ptr(p_frm_heap_hd->tailAllocator, size), alignment);

    if (nn_si_get_u_int_ptr(new_block) < nn_si_get_u_int_ptr(p_frm_heap_hd->headAllocator)) {
        return 0;
    }

    fill_alloc_memory(
            get_heap_head_ptr_from_frm_heap_head(p_frm_heap_hd),
            new_block,
            get_offset_from_ptr(new_block, p_frm_heap_hd->tailAllocator)
    );

    p_frm_heap_hd->tailAllocator = new_block;

    return new_block;
}

extern "C" {
void free_head(NNSiFndHeapHead* p_heap_hd)
{
    NNSiFndFrmHeapHead* p_frm_heap_hd = get_frm_heap_head_ptr_from_heap_head(p_heap_hd);

    p_frm_heap_hd->headAllocator = p_heap_hd->heapStart;
    p_frm_heap_hd->pState = 0;
}

void free_tail(NNSiFndHeapHead* p_heap_hd)
{
    NNSiFndFrmHeapHead* p_frm_heap_hd = get_frm_heap_head_ptr_from_heap_head(p_heap_hd);

    {
        NNSiFndFrmHeapState* pState;
        for (pState = p_frm_heap_hd->pState; pState; pState = pState->pPrevState) {
            pState->tailAllocator = p_heap_hd->heapEnd;
        }
    }

    p_frm_heap_hd->tailAllocator = p_heap_hd->heapEnd;
}

NNSFndHeapHandle NNS_FndCreateFrmHeapEx(void* startAddress, u32 size, u16 optFlag)
{
    void* end_address;

    end_address = NNSi_FndRoundDownPtr(add_u32_to_ptr(startAddress, size), MIN_ALIGNMENT);
    startAddress = NNSi_FndRoundUpPtr(startAddress, MIN_ALIGNMENT);

    if (nn_si_get_u_int_ptr(startAddress) > nn_si_get_u_int_ptr(end_address)
        || get_offset_from_ptr(startAddress, end_address)
                < sizeof(NNSiFndHeapHead) + sizeof(NNSiFndFrmHeapHead)) {
        return 0;
    }

    {
        NNSiFndHeapHead* p_h_head = init_frame_heap(startAddress, end_address, optFlag);
        return p_h_head;
    }
}

void NNS_FndDestroyFrmHeap(NNSFndHeapHandle heap)
{
    NNSi_FndFinalizeHeap(heap);
}

void* NNS_FndAllocFromFrmHeapEx(NNSFndHeapHandle heap, u32 size, int alignment)
{
    void* memory = 0;
    NNSiFndFrmHeapHead* p_frm_heap_hd;

    p_frm_heap_hd = get_frm_heap_head_ptr_from_heap_head(heap);

    if (size == 0) {
        size = 1;
    }

    size = NNSi_FndRoundUp(size, MIN_ALIGNMENT);

    if (alignment >= 0) {
        memory = alloc_from_head(p_frm_heap_hd, size, alignment);
    } else {
        memory = alloc_from_tail(p_frm_heap_hd, size, -alignment);
    }

    return memory;
}

void NNS_FndFreeToFrmHeap(NNSFndHeapHandle heap, int mode)
{
    if (mode & NNS_FND_FRMHEAP_FREE_HEAD) {
        free_head(heap);
    }

    if (mode & NNS_FND_FRMHEAP_FREE_TAIL) {
        free_tail(heap);
    }
}

u32 NNS_FndGetAllocatableSizeForFrmHeapEx(NNSFndHeapHandle heap, int alignment)
{
    alignment = abs(alignment);

    {
        const NNSiFndFrmHeapHead* p_frm_heap_hd = get_frm_heap_head_ptr_from_heap_head(heap);
        const void* block = NNSi_FndRoundUpPtr(p_frm_heap_hd->headAllocator, alignment);

        if (nn_si_get_u_int_ptr(block) > nn_si_get_u_int_ptr(p_frm_heap_hd->tailAllocator)) {
            return 0;
        }

        return get_offset_from_ptr(block, p_frm_heap_hd->tailAllocator);
    }
}

int NNS_FndRecordStateForFrmHeap(NNSFndHeapHandle heap, u32 tagName)
{
    {
        NNSiFndFrmHeapHead* p_frm_heap_hd = get_frm_heap_head_ptr_from_heap_head(heap);
        void* old_head_allocator = p_frm_heap_hd->headAllocator;

        NNSiFndFrmHeapState* pState = (NNSiFndFrmHeapState*)alloc_from_head(
                p_frm_heap_hd, sizeof(NNSiFndFrmHeapState), MIN_ALIGNMENT
        );
        if (!pState) {
            return 0;
        }

        pState->tagName = tagName;
        pState->headAllocator = old_head_allocator;
        pState->tailAllocator = p_frm_heap_hd->tailAllocator;
        pState->pPrevState = p_frm_heap_hd->pState;

        p_frm_heap_hd->pState = pState;

        return 1;
    }
}

int NNS_FndFreeByStateToFrmHeap(NNSFndHeapHandle heap, u32 tagName)
{
    {
        NNSiFndFrmHeapHead* p_frm_heap_hd = get_frm_heap_head_ptr_from_heap_head(heap);
        NNSiFndFrmHeapState* pState = p_frm_heap_hd->pState;

        if (tagName != 0) {
            for (; pState; pState = pState->pPrevState) {
                if (pState->tagName == tagName)
                    break;
            }
        }

        if (!pState) {
            return 0;
        }

        p_frm_heap_hd->headAllocator = pState->headAllocator;
        p_frm_heap_hd->tailAllocator = pState->tailAllocator;

        p_frm_heap_hd->pState = pState->pPrevState;

        return 1;
    }
}

u32 NNS_FndAdjustFrmHeap(NNSFndHeapHandle heap)
{
    {
        NNSiFndHeapHead* p_heap_hd = heap;
        NNSiFndFrmHeapHead* p_frm_heap_hd = get_frm_heap_head_ptr_from_heap_head(p_heap_hd);

        if (0 < get_offset_from_ptr(p_frm_heap_hd->tailAllocator, p_heap_hd->heapEnd)) {
            return 0;
        }

        p_frm_heap_hd->tailAllocator = p_heap_hd->heapEnd = p_frm_heap_hd->headAllocator;
        return get_offset_from_ptr(heap, p_heap_hd->heapEnd);
    }
}

u32 NNS_FndResizeForMBlockFrmHeap(NNSFndHeapHandle heap, void* memBlock, u32 new_size)
{
    NNSiFndHeapHead* p_heap_hd = 0;
    NNSiFndFrmHeapHead* p_frm_heap_hd = 0;

    p_heap_hd = heap;
    p_frm_heap_hd = get_frm_heap_head_ptr_from_heap_head(p_heap_hd);

    if (new_size == 0) {
        new_size = 1;
    }

    new_size = NNSi_FndRoundUp(new_size, MIN_ALIGNMENT);

    {
        const u32 old_size = get_offset_from_ptr(memBlock, p_frm_heap_hd->headAllocator);
        void* end_address = add_u32_to_ptr(memBlock, new_size);

        if (new_size == old_size) {
            return new_size;
        }

        if (new_size > old_size) {
            if (compare_ptr(end_address, p_frm_heap_hd->tailAllocator) > 0) {
                return 0;
            }

            fill_alloc_memory(heap, p_frm_heap_hd->headAllocator, new_size - old_size);
        }

        p_frm_heap_hd->headAllocator = end_address;
        return new_size;
    }
}
}
