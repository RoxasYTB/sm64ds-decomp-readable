#include "nnsys/fnd/nns_foundation.h"
#include "msl/msl_stdlib.h"
#include "nitro/mi/mi_memory_ops.h"

#define HEAP_GROUP_ID_SHIFT   0
#define HEAP_GROUP_ID_BITS    8
#define MBLOCK_ALIGN_SHIFT    8
#define MBLOCK_ALIGN_BITS     7
#define MBLOCK_MODE_SHIFT     15
#define MBLOCK_MODE_BITS      1
#define MBLOCK_NO_SIZE        0xffffffff

extern "C" {
#define MBLOCK_FREE_SIGNATURE 0x4652
#define MBLOCK_USED_SIGNATURE 0x5544
#define MIN_ALIGNMENT 4

#define NNSi_FndRoundUp(value, alignment) (((value) + (alignment - 1)) & ~(alignment - 1))
#define NNSi_FndRoundUpPtr(ptr, alignment) ((void *)NNSi_FndRoundUp(nn_si_get_u_int_ptr(ptr), alignment))
#define NNSi_FndRoundDown(value, alignment) ((value) & ~(alignment - 1))
#define NNSi_FndRoundDownPtr(ptr, alignment) ((void *)NNSi_FndRoundDown(nn_si_get_u_int_ptr(ptr), alignment))

#define NNSi_FndGetBitValue(data, st, bits) (((data) >> (st)) & ((1 << (bits)) - 1))
#define NNSi_FndSetBitValue(data, st, bits, val)                                                   \
    do {                                                                                           \
        u32 mask_bits = (u32)((1 << (bits)) - 1);                                                   \
        u32 new_val = (val) & mask_bits;                                                             \
        (void)(mask_bits <<= st);                                                                   \
        (data) &= ~mask_bits;                                                                       \
        (data) |= new_val << (st);                                                                  \
    } while (0)

static inline u32 nn_si_get_u_int_ptr(const void *ptr) {
    return (u32)ptr;
}

static inline u32 get_offset_from_ptr(const void *start, const void *end) {
    return nn_si_get_u_int_ptr(end) - nn_si_get_u_int_ptr(start);
}

static inline void *add_u32_to_ptr(void *ptr, u32 val) {
    return (void *)(nn_si_get_u_int_ptr(ptr) + val);
}

static inline void *sub_u32_to_ptr(void *ptr, u32 val) {
    return (void *)(nn_si_get_u_int_ptr(ptr) - val);
}

static inline int compare_ptr(const void *a, const void *b) {
    return (const u8 *)a - (const u8 *)b;
}

static inline u16 get_opt_for_heap(const NNSiFndHeapHead *p_heap_hd) {
    return (u16)NNSi_FndGetBitValue(p_heap_hd->attribute, HEAP_GROUP_ID_SHIFT, HEAP_GROUP_ID_BITS);
}

static inline void fill_alloc_memory(NNSiFndHeapHead *p_heap_hd, void *address, u32 size) {
    if (get_opt_for_heap(p_heap_hd) & 1) {
        volatile int fill = 0;
        MI_CpuFill32(address, fill, size);
    }
}

static inline NNSiFndExpHeapHead *get_exp_heap_head_ptr_from_heap_head(NNSiFndHeapHead *p_h_head) {
    return (NNSiFndExpHeapHead *)add_u32_to_ptr(p_h_head, sizeof(NNSiFndHeapHead));
}

static inline NNSiFndHeapHead *get_heap_head_ptr_from_exp_heap_head(NNSiFndExpHeapHead *p_eh_head) {
    return (NNSiFndHeapHead *)sub_u32_to_ptr(p_eh_head, sizeof(NNSiFndHeapHead));
}

static inline NNSiFndExpHeapHead *get_exp_heap_head_ptr_from_handle(NNSFndHeapHandle heap) {
    return get_exp_heap_head_ptr_from_heap_head(heap);
}

static inline void *get_mem_ptr_for_m_block(NNSiFndExpHeapMBlockHead *p_m_blk_hd) {
    return add_u32_to_ptr(p_m_blk_hd, sizeof(NNSiFndExpHeapMBlockHead));
}

static inline NNSiFndExpHeapMBlockHead *get_m_block_head_ptr(void *memBlock) {
    return (NNSiFndExpHeapMBlockHead *)sub_u32_to_ptr(memBlock, sizeof(NNSiFndExpHeapMBlockHead));
}

static inline const NNSiFndExpHeapMBlockHead *get_m_block_head_c_ptr(const void *memBlock) {
    return (const NNSiFndExpHeapMBlockHead *)(nn_si_get_u_int_ptr(memBlock) -
                                              sizeof(NNSiFndExpHeapMBlockHead));
}

static inline void *get_m_block_end_addr(NNSiFndExpHeapMBlockHead *p_mb_head) {
    return add_u32_to_ptr(get_mem_ptr_for_m_block(p_mb_head), p_mb_head->blockSize);
}

static inline u16 get_alignment_for_m_block(const NNSiFndExpHeapMBlockHead *p_m_blk_hd) {
    return (u16)NNSi_FndGetBitValue(p_m_blk_hd->attribute, MBLOCK_ALIGN_SHIFT, MBLOCK_ALIGN_BITS);
}

static inline void set_alignment_for_m_block(NNSiFndExpHeapMBlockHead *p_m_blk_hd, u16 alignment) {
    NNSi_FndSetBitValue(p_m_blk_hd->attribute, MBLOCK_ALIGN_SHIFT, MBLOCK_ALIGN_BITS, alignment);
}

static inline void set_group_id_for_m_block(NNSiFndExpHeapMBlockHead *p_mb_head, u16 id) {
    NNSi_FndSetBitValue(p_mb_head->attribute, HEAP_GROUP_ID_SHIFT, HEAP_GROUP_ID_BITS, id);
}

static inline void set_alloc_dir_for_m_block(NNSiFndExpHeapMBlockHead *p_mb_head, u16 mode) {
    NNSi_FndSetBitValue(p_mb_head->attribute, MBLOCK_MODE_SHIFT, MBLOCK_MODE_BITS, mode);
}

static inline u16 get_alloc_mode(NNSiFndExpHeapHead *p_eh_head) {
    return (u16)NNSi_FndGetBitValue(p_eh_head->feature, 0, 1);
}

static inline void set_alloc_mode(NNSiFndExpHeapHead *p_eh_head, u16 mode) {
    NNSi_FndSetBitValue(p_eh_head->feature, 0, 1, mode);
}

void get_region_of_m_block(NNSiMemRegion *region, NNSiFndExpHeapMBlockHead *block) {
    region->start = sub_u32_to_ptr(block, get_alignment_for_m_block(block));
    region->end = get_m_block_end_addr(block);
}

NNSiFndExpHeapMBlockHead *remove_m_block(NNSiFndExpMBlockList *list,
                                       NNSiFndExpHeapMBlockHead *block) {
    NNSiFndExpHeapMBlockHead *const prev = block->pMBHeadPrev;
    NNSiFndExpHeapMBlockHead *const next = block->pMBHeadNext;

    if (prev != 0) {
        prev->pMBHeadNext = next;
    } else {
        list->head = next;
    }

    if (next != 0) {
        next->pMBHeadPrev = prev;
    } else {
        list->tail = prev;
    }

    return prev;
}

NNSiFndExpHeapMBlockHead *insert_m_block(NNSiFndExpMBlockList *list, NNSiFndExpHeapMBlockHead *target,
                                       NNSiFndExpHeapMBlockHead *prev) {
    NNSiFndExpHeapMBlockHead *next;

    target->pMBHeadPrev = prev;
    if (prev != 0) {
        next = prev->pMBHeadNext;
        prev->pMBHeadNext = target;
    } else {
        next = list->head;
        list->head = target;
    }

    target->pMBHeadNext = next;
    if (next != 0) {
        next->pMBHeadPrev = target;
    } else {
        list->tail = target;
    }

    return target;
}

static inline void append_m_block(NNSiFndExpMBlockList *list, NNSiFndExpHeapMBlockHead *block) {
    (void)insert_m_block(list, block, list->tail);
}

NNSiFndExpHeapMBlockHead *init_m_block(const NNSiMemRegion *p_region, u16 signature) {
    NNSiFndExpHeapMBlockHead *block = (NNSiFndExpHeapMBlockHead *)p_region->start;

    block->signature = signature;
    block->attribute = 0;
    block->blockSize = get_offset_from_ptr(get_mem_ptr_for_m_block(block), p_region->end);
    block->pMBHeadPrev = 0;
    block->pMBHeadNext = 0;

    return block;
}

static inline NNSiFndExpHeapMBlockHead *init_free_m_block(const NNSiMemRegion *p_region) {
    return init_m_block(p_region, MBLOCK_FREE_SIGNATURE);
}

NNSiFndHeapHead *init_exp_heap(void *startAddress, void *end_address, u16 optFlag) {
    NNSiFndHeapHead *p_heap_hd = (NNSiFndHeapHead *)startAddress;
    NNSiFndExpHeapHead *p_exp_heap_hd = get_exp_heap_head_ptr_from_heap_head(p_heap_hd);

    NNSi_FndInitHeapHead(p_heap_hd, 0x45585048,
                         add_u32_to_ptr(p_exp_heap_hd, sizeof(NNSiFndExpHeapHead)), end_address, optFlag);

    p_exp_heap_hd->groupID = 0;
    p_exp_heap_hd->feature = 0;
    set_alloc_mode(p_exp_heap_hd, 0);

    {
        NNSiFndExpHeapMBlockHead *p_mb_head;
        NNSiMemRegion region;

        region.start = p_heap_hd->heapStart;
        region.end = p_heap_hd->heapEnd;
        p_mb_head = init_free_m_block(&region);

        p_exp_heap_hd->mbFreeList.head = p_mb_head;
        p_exp_heap_hd->mbFreeList.tail = p_mb_head;
        p_exp_heap_hd->mbUsedList.head = 0;
        p_exp_heap_hd->mbUsedList.tail = 0;
    }

    return p_heap_hd;
}

void *alloc_used_block_from_free_block(NNSiFndExpHeapHead *p_eh_head,
                                  NNSiFndExpHeapMBlockHead *p_mb_head_free, void *mblock, u32 size,
                                  u16 direction) {
    NNSiMemRegion freeRgnT;
    NNSiMemRegion freeRgnB;
    NNSiFndExpHeapMBlockHead *p_mb_head_free_prev;

    get_region_of_m_block(&freeRgnT, p_mb_head_free);
    freeRgnB.end = freeRgnT.end;
    freeRgnB.start = add_u32_to_ptr(mblock, size);
    freeRgnT.end = sub_u32_to_ptr(mblock, sizeof(NNSiFndExpHeapMBlockHead));

    p_mb_head_free_prev = remove_m_block(&p_eh_head->mbFreeList, p_mb_head_free);

    if (get_offset_from_ptr(freeRgnT.start, freeRgnT.end) < sizeof(NNSiFndExpHeapMBlockHead)) {
        freeRgnT.end = freeRgnT.start;
    } else {
        p_mb_head_free_prev =
            insert_m_block(&p_eh_head->mbFreeList, init_free_m_block(&freeRgnT), p_mb_head_free_prev);
    }

    if (get_offset_from_ptr(freeRgnB.start, freeRgnB.end) < sizeof(NNSiFndExpHeapMBlockHead)) {
        freeRgnB.start = freeRgnB.end;
    } else {
        (void)insert_m_block(&p_eh_head->mbFreeList, init_free_m_block(&freeRgnB), p_mb_head_free_prev);
    }

    fill_alloc_memory(get_heap_head_ptr_from_exp_heap_head(p_eh_head), freeRgnT.end,
                    get_offset_from_ptr(freeRgnT.end, freeRgnB.start));

    {
        NNSiFndExpHeapMBlockHead *p_mb_head_new_used;
        NNSiMemRegion region;

        region.start = sub_u32_to_ptr(mblock, sizeof(NNSiFndExpHeapMBlockHead));
        region.end = freeRgnB.start;

        p_mb_head_new_used = init_m_block(&region, MBLOCK_USED_SIGNATURE);
        set_alloc_dir_for_m_block(p_mb_head_new_used, direction);
        set_alignment_for_m_block(p_mb_head_new_used, (u16)get_offset_from_ptr(freeRgnT.end, p_mb_head_new_used));
        set_group_id_for_m_block(p_mb_head_new_used, p_eh_head->groupID);
        append_m_block(&p_eh_head->mbUsedList, p_mb_head_new_used);
    }

    return mblock;
}

void *alloc_from_head(NNSiFndHeapHead *p_heap_hd, u32 size, int alignment) {
    NNSiFndExpHeapHead *p_exp_heap_hd = get_exp_heap_head_ptr_from_heap_head(p_heap_hd);
    const int b_alloc_first = get_alloc_mode(p_exp_heap_hd) == 0;

    NNSiFndExpHeapMBlockHead *p_m_blk_hd = 0;
    NNSiFndExpHeapMBlockHead *p_m_blk_hd_found = 0;
    u32 found_size = MBLOCK_NO_SIZE;
    void *found_m_block = 0;

    for (p_m_blk_hd = p_exp_heap_hd->mbFreeList.head; p_m_blk_hd; p_m_blk_hd = p_m_blk_hd->pMBHeadNext) {
        void *const mblock = get_mem_ptr_for_m_block(p_m_blk_hd);
        void *const req_m_block = NNSi_FndRoundUpPtr(mblock, alignment);
        const u32 offset = get_offset_from_ptr(mblock, req_m_block);

        if (p_m_blk_hd->blockSize >= size + offset && found_size > p_m_blk_hd->blockSize) {
            p_m_blk_hd_found = p_m_blk_hd;
            found_size = p_m_blk_hd->blockSize;
            found_m_block = req_m_block;

            if (b_alloc_first || found_size == size) {
                break;
            }
        }
    }

    if (!p_m_blk_hd_found) {
        return 0;
    }

    return alloc_used_block_from_free_block(p_exp_heap_hd, p_m_blk_hd_found, found_m_block, size, 0);
}

void *alloc_from_tail(NNSiFndHeapHead *p_heap_hd, u32 size, int alignment) {
    NNSiFndExpHeapHead *p_exp_heap_hd = get_exp_heap_head_ptr_from_heap_head(p_heap_hd);
    const int b_alloc_first = get_alloc_mode(p_exp_heap_hd) == 0;

    NNSiFndExpHeapMBlockHead *p_m_blk_hd = 0;
    NNSiFndExpHeapMBlockHead *p_m_blk_hd_found = 0;
    u32 found_size = MBLOCK_NO_SIZE;
    void *found_m_block = 0;

    for (p_m_blk_hd = p_exp_heap_hd->mbFreeList.tail; p_m_blk_hd; p_m_blk_hd = p_m_blk_hd->pMBHeadPrev) {
        void *const mblock = get_mem_ptr_for_m_block(p_m_blk_hd);
        void *const mblock_end = add_u32_to_ptr(mblock, p_m_blk_hd->blockSize);
        void *const req_m_block = NNSi_FndRoundDownPtr(sub_u32_to_ptr(mblock_end, size), alignment);

        if (compare_ptr(req_m_block, mblock) >= 0 && found_size > p_m_blk_hd->blockSize) {
            p_m_blk_hd_found = p_m_blk_hd;
            found_size = p_m_blk_hd->blockSize;
            found_m_block = req_m_block;

            if (b_alloc_first || found_size == size) {
                break;
            }
        }
    }

    if (!p_m_blk_hd_found) {
        return 0;
    }

    return alloc_used_block_from_free_block(p_exp_heap_hd, p_m_blk_hd_found, found_m_block, size, 1);
}

int recycle_region(NNSiFndExpHeapHead *p_eh_head, const NNSiMemRegion *p_region) {
    NNSiFndExpHeapMBlockHead *p_blk_pr_free = 0;
    NNSiMemRegion freeRgn = *p_region;

    {
        NNSiFndExpHeapMBlockHead *p_blk;

        for (p_blk = p_eh_head->mbFreeList.head; p_blk; p_blk = p_blk->pMBHeadNext) {
            if (p_blk < p_region->start) {
                p_blk_pr_free = p_blk;
                continue;
            }

            if (p_blk == p_region->end) {
                freeRgn.end = get_m_block_end_addr(p_blk);
                (void)remove_m_block(&p_eh_head->mbFreeList, p_blk);
            }
            break;
        }
    }

    if (p_blk_pr_free && get_m_block_end_addr(p_blk_pr_free) == p_region->start) {
        freeRgn.start = p_blk_pr_free;
        p_blk_pr_free = remove_m_block(&p_eh_head->mbFreeList, p_blk_pr_free);
    }

    if (get_offset_from_ptr(freeRgn.start, freeRgn.end) < sizeof(NNSiFndExpHeapMBlockHead)) {
        return 0;
    }

    (void)insert_m_block(&p_eh_head->mbFreeList, init_free_m_block(&freeRgn), p_blk_pr_free);

    return 1;
}

NNSFndHeapHandle NNS_FndCreateExpHeapEx(void *startAddress, u32 size, u16 optFlag) {
    void *end_address;

    end_address = NNSi_FndRoundDownPtr(add_u32_to_ptr(startAddress, size), MIN_ALIGNMENT);
    startAddress = NNSi_FndRoundUpPtr(startAddress, MIN_ALIGNMENT);

    if (nn_si_get_u_int_ptr(startAddress) > nn_si_get_u_int_ptr(end_address) ||
        get_offset_from_ptr(startAddress, end_address) <
            sizeof(NNSiFndHeapHead) + sizeof(NNSiFndExpHeapHead) +
                sizeof(NNSiFndExpHeapMBlockHead) + MIN_ALIGNMENT) {
        return 0;
    }

    {
        NNSiFndHeapHead *p_heap_hd = init_exp_heap(startAddress, end_address, optFlag);
        return p_heap_hd;
    }
}

void NNS_FndDestroyExpHeap(NNSFndHeapHandle heap) {
    NNSi_FndFinalizeHeap(heap);
}

void *NNS_FndAllocFromExpHeapEx(NNSFndHeapHandle heap, u32 size, int alignment) {
    void *memory = 0;

    if (size == 0) {
        size = 1;
    }

    size = NNSi_FndRoundUp(size, MIN_ALIGNMENT);

    if (alignment >= 0) {
        memory = alloc_from_head(heap, size, alignment);
    } else {
        memory = alloc_from_tail(heap, size, -alignment);
    }

    return memory;
}

u32 NNS_FndResizeForMBlockExpHeap(NNSFndHeapHandle heap, void *memBlock, u32 size) {
    NNSiFndExpHeapHead *p_eh_head;
    NNSiFndExpHeapMBlockHead *p_mb_head;

    p_eh_head = get_exp_heap_head_ptr_from_handle(heap);
    p_mb_head = get_m_block_head_ptr(memBlock);

    size = NNSi_FndRoundUp(size, MIN_ALIGNMENT);
    if (size == p_mb_head->blockSize) {
        return size;
    }

    if (size > p_mb_head->blockSize) {
        void *cr_used_end = get_m_block_end_addr(p_mb_head);
        NNSiFndExpHeapMBlockHead *block;

        for (block = p_eh_head->mbFreeList.head; block; block = block->pMBHeadNext) {
            if (block == cr_used_end) {
                break;
            }
        }

        if (!block ||
            size > p_mb_head->blockSize + sizeof(NNSiFndExpHeapMBlockHead) + block->blockSize) {
            return 0;
        }

        {
            NNSiMemRegion rgn_new_free;
            void *old_free_start;
            NNSiFndExpHeapMBlockHead *next_block_prev;

            get_region_of_m_block(&rgn_new_free, block);
            next_block_prev = remove_m_block(&p_eh_head->mbFreeList, block);

            old_free_start = rgn_new_free.start;
            rgn_new_free.start = add_u32_to_ptr(memBlock, size);

            if (get_offset_from_ptr(rgn_new_free.start, rgn_new_free.end) <
                sizeof(NNSiFndExpHeapMBlockHead)) {
                rgn_new_free.start = rgn_new_free.end;
            }

            p_mb_head->blockSize = get_offset_from_ptr(memBlock, rgn_new_free.start);

            if (get_offset_from_ptr(rgn_new_free.start, rgn_new_free.end) >=
                sizeof(NNSiFndExpHeapMBlockHead)) {
                (void)insert_m_block(&p_eh_head->mbFreeList, init_free_m_block(&rgn_new_free),
                                   next_block_prev);
            }

            fill_alloc_memory(heap, old_free_start, get_offset_from_ptr(old_free_start, rgn_new_free.start));
        }
    } else {
        NNSiMemRegion rgn_new_free;
        const u32 old_block_size = p_mb_head->blockSize;

        rgn_new_free.start = add_u32_to_ptr(memBlock, size);
        rgn_new_free.end = get_m_block_end_addr(p_mb_head);

        p_mb_head->blockSize = size;

        if (!recycle_region(p_eh_head, &rgn_new_free)) {
            p_mb_head->blockSize = old_block_size;
        }
    }

    return p_mb_head->blockSize;
}

void NNS_FndFreeToExpHeap(NNSFndHeapHandle heap, void *memBlock) {
    NNSiFndHeapHead *p_heap_hd = heap;
    NNSiFndExpHeapHead *p_exp_heap_hd = get_exp_heap_head_ptr_from_handle(p_heap_hd);
    NNSiFndExpHeapMBlockHead *p_mb_head = get_m_block_head_ptr(memBlock);
    NNSiMemRegion region;

    get_region_of_m_block(&region, p_mb_head);
    (void)remove_m_block(&p_exp_heap_hd->mbUsedList, p_mb_head);
    (void)recycle_region(p_exp_heap_hd, &region);
}

u32 NNS_FndGetTotalFreeSizeForExpHeap(NNSFndHeapHandle heap) {
    u32 sum_size = 0;
    NNSiFndExpHeapHead *p_eh_head = get_exp_heap_head_ptr_from_handle(heap);
    NNSiFndExpHeapMBlockHead *p_mb_head;

    for (p_mb_head = p_eh_head->mbFreeList.head; p_mb_head; p_mb_head = p_mb_head->pMBHeadNext) {
        sum_size += p_mb_head->blockSize;
    }

    return sum_size;
}

u32 NNS_FndGetAllocatableSizeForExpHeapEx(NNSFndHeapHandle heap, int alignment) {
    alignment = abs(alignment);

    {
        NNSiFndExpHeapHead *p_eh_head = get_exp_heap_head_ptr_from_handle(heap);
        u32 maxSize = 0;
        u32 offset_min = MBLOCK_NO_SIZE;
        NNSiFndExpHeapMBlockHead *p_m_blk_hd;

        for (p_m_blk_hd = p_eh_head->mbFreeList.head; p_m_blk_hd; p_m_blk_hd = p_m_blk_hd->pMBHeadNext) {
            void *base_address = NNSi_FndRoundUpPtr(get_mem_ptr_for_m_block(p_m_blk_hd), alignment);

            if (nn_si_get_u_int_ptr(base_address) < nn_si_get_u_int_ptr(get_m_block_end_addr(p_m_blk_hd))) {
                const u32 blockSize = get_offset_from_ptr(base_address, get_m_block_end_addr(p_m_blk_hd));
                const u32 offset = get_offset_from_ptr(get_mem_ptr_for_m_block(p_m_blk_hd), base_address);

                if (maxSize < blockSize || (maxSize == blockSize && offset_min > offset)) {
                    maxSize = blockSize;
                    offset_min = offset;
                }
            }
        }

        return maxSize;
    }
}

u16 NNS_FndSetGroupIDForExpHeap(NNSFndHeapHandle heap, u32 groupID) {
    NNSiFndExpHeapHead *p_eh_head = get_exp_heap_head_ptr_from_handle(heap);
    u16 old_group_id = p_eh_head->groupID;
    p_eh_head->groupID = groupID;

    return old_group_id;
}

u16 NNS_FndGetGroupIDForExpHeap(NNSFndHeapHandle heap) {
    return get_exp_heap_head_ptr_from_handle(heap)->groupID;
}

void NNS_FndVisitAllocatedForExpHeap(NNSFndHeapHandle heap, NNSFndHeapVisitor visitor,
                                     u32 userParam) {
    NNSiFndExpHeapMBlockHead *p_mb_head = get_exp_heap_head_ptr_from_handle(heap)->mbUsedList.head;

    while (p_mb_head) {
        NNSiFndExpHeapMBlockHead *pMBHeadNext = p_mb_head->pMBHeadNext;
        (*visitor)(get_mem_ptr_for_m_block(p_mb_head), heap, userParam);
        p_mb_head = pMBHeadNext;
    }
}

u32 NNS_FndGetSizeForMBlockExpHeap(const void *memBlock) {
    return get_m_block_head_c_ptr(memBlock)->blockSize;
}
}
