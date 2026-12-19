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
#define NNSi_FndRoundUpPtr(ptr, alignment) ((void *)NNSi_FndRoundUp(NNSiGetUIntPtr(ptr), alignment))
#define NNSi_FndRoundDown(value, alignment) ((value) & ~(alignment - 1))
#define NNSi_FndRoundDownPtr(ptr, alignment) ((void *)NNSi_FndRoundDown(NNSiGetUIntPtr(ptr), alignment))

#define NNSi_FndGetBitValue(data, st, bits) (((data) >> (st)) & ((1 << (bits)) - 1))
#define NNSi_FndSetBitValue(data, st, bits, val)                                                   \
    do {                                                                                           \
        u32 maskBits = (u32)((1 << (bits)) - 1);                                                   \
        u32 newVal = (val) & maskBits;                                                             \
        (void)(maskBits <<= st);                                                                   \
        (data) &= ~maskBits;                                                                       \
        (data) |= newVal << (st);                                                                  \
    } while (0)

static inline u32 NNSiGetUIntPtr(const void *ptr) {
    return (u32)ptr;
}

static inline u32 GetOffsetFromPtr(const void *start, const void *end) {
    return NNSiGetUIntPtr(end) - NNSiGetUIntPtr(start);
}

static inline void *AddU32ToPtr(void *ptr, u32 val) {
    return (void *)(NNSiGetUIntPtr(ptr) + val);
}

static inline void *SubU32ToPtr(void *ptr, u32 val) {
    return (void *)(NNSiGetUIntPtr(ptr) - val);
}

static inline int ComparePtr(const void *a, const void *b) {
    return (const u8 *)a - (const u8 *)b;
}

static inline u16 GetOptForHeap(const NNSiFndHeapHead *pHeapHd) {
    return (u16)NNSi_FndGetBitValue(pHeapHd->attribute, HEAP_GROUP_ID_SHIFT, HEAP_GROUP_ID_BITS);
}

static inline void FillAllocMemory(NNSiFndHeapHead *pHeapHd, void *address, u32 size) {
    if (GetOptForHeap(pHeapHd) & 1) {
        volatile int fill = 0;
        MI_CpuFill32(address, fill, size);
    }
}

static inline NNSiFndExpHeapHead *GetExpHeapHeadPtrFromHeapHead(NNSiFndHeapHead *pHHead) {
    return (NNSiFndExpHeapHead *)AddU32ToPtr(pHHead, sizeof(NNSiFndHeapHead));
}

static inline NNSiFndHeapHead *GetHeapHeadPtrFromExpHeapHead(NNSiFndExpHeapHead *pEHHead) {
    return (NNSiFndHeapHead *)SubU32ToPtr(pEHHead, sizeof(NNSiFndHeapHead));
}

static inline NNSiFndExpHeapHead *GetExpHeapHeadPtrFromHandle(NNSFndHeapHandle heap) {
    return GetExpHeapHeadPtrFromHeapHead(heap);
}

static inline void *GetMemPtrForMBlock(NNSiFndExpHeapMBlockHead *pMBlkHd) {
    return AddU32ToPtr(pMBlkHd, sizeof(NNSiFndExpHeapMBlockHead));
}

static inline NNSiFndExpHeapMBlockHead *GetMBlockHeadPtr(void *memBlock) {
    return (NNSiFndExpHeapMBlockHead *)SubU32ToPtr(memBlock, sizeof(NNSiFndExpHeapMBlockHead));
}

static inline const NNSiFndExpHeapMBlockHead *GetMBlockHeadCPtr(const void *memBlock) {
    return (const NNSiFndExpHeapMBlockHead *)(NNSiGetUIntPtr(memBlock) -
                                              sizeof(NNSiFndExpHeapMBlockHead));
}

static inline void *GetMBlockEndAddr(NNSiFndExpHeapMBlockHead *pMBHead) {
    return AddU32ToPtr(GetMemPtrForMBlock(pMBHead), pMBHead->blockSize);
}

static inline u16 GetAlignmentForMBlock(const NNSiFndExpHeapMBlockHead *pMBlkHd) {
    return (u16)NNSi_FndGetBitValue(pMBlkHd->attribute, MBLOCK_ALIGN_SHIFT, MBLOCK_ALIGN_BITS);
}

static inline void SetAlignmentForMBlock(NNSiFndExpHeapMBlockHead *pMBlkHd, u16 alignment) {
    NNSi_FndSetBitValue(pMBlkHd->attribute, MBLOCK_ALIGN_SHIFT, MBLOCK_ALIGN_BITS, alignment);
}

static inline void SetGroupIDForMBlock(NNSiFndExpHeapMBlockHead *pMBHead, u16 id) {
    NNSi_FndSetBitValue(pMBHead->attribute, HEAP_GROUP_ID_SHIFT, HEAP_GROUP_ID_BITS, id);
}

static inline void SetAllocDirForMBlock(NNSiFndExpHeapMBlockHead *pMBHead, u16 mode) {
    NNSi_FndSetBitValue(pMBHead->attribute, MBLOCK_MODE_SHIFT, MBLOCK_MODE_BITS, mode);
}

static inline u16 GetAllocMode(NNSiFndExpHeapHead *pEHHead) {
    return (u16)NNSi_FndGetBitValue(pEHHead->feature, 0, 1);
}

static inline void SetAllocMode(NNSiFndExpHeapHead *pEHHead, u16 mode) {
    NNSi_FndSetBitValue(pEHHead->feature, 0, 1, mode);
}

void GetRegionOfMBlock(NNSiMemRegion *region, NNSiFndExpHeapMBlockHead *block) {
    region->start = SubU32ToPtr(block, GetAlignmentForMBlock(block));
    region->end = GetMBlockEndAddr(block);
}

NNSiFndExpHeapMBlockHead *RemoveMBlock(NNSiFndExpMBlockList *list,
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

NNSiFndExpHeapMBlockHead *InsertMBlock(NNSiFndExpMBlockList *list, NNSiFndExpHeapMBlockHead *target,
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

static inline void AppendMBlock(NNSiFndExpMBlockList *list, NNSiFndExpHeapMBlockHead *block) {
    (void)InsertMBlock(list, block, list->tail);
}

NNSiFndExpHeapMBlockHead *InitMBlock(const NNSiMemRegion *pRegion, u16 signature) {
    NNSiFndExpHeapMBlockHead *block = (NNSiFndExpHeapMBlockHead *)pRegion->start;

    block->signature = signature;
    block->attribute = 0;
    block->blockSize = GetOffsetFromPtr(GetMemPtrForMBlock(block), pRegion->end);
    block->pMBHeadPrev = 0;
    block->pMBHeadNext = 0;

    return block;
}

static inline NNSiFndExpHeapMBlockHead *InitFreeMBlock(const NNSiMemRegion *pRegion) {
    return InitMBlock(pRegion, MBLOCK_FREE_SIGNATURE);
}

NNSiFndHeapHead *InitExpHeap(void *startAddress, void *endAddress, u16 optFlag) {
    NNSiFndHeapHead *pHeapHd = (NNSiFndHeapHead *)startAddress;
    NNSiFndExpHeapHead *pExpHeapHd = GetExpHeapHeadPtrFromHeapHead(pHeapHd);

    NNSi_FndInitHeapHead(pHeapHd, 0x45585048,
                         AddU32ToPtr(pExpHeapHd, sizeof(NNSiFndExpHeapHead)), endAddress, optFlag);

    pExpHeapHd->groupID = 0;
    pExpHeapHd->feature = 0;
    SetAllocMode(pExpHeapHd, 0);

    {
        NNSiFndExpHeapMBlockHead *pMBHead;
        NNSiMemRegion region;

        region.start = pHeapHd->heapStart;
        region.end = pHeapHd->heapEnd;
        pMBHead = InitFreeMBlock(&region);

        pExpHeapHd->mbFreeList.head = pMBHead;
        pExpHeapHd->mbFreeList.tail = pMBHead;
        pExpHeapHd->mbUsedList.head = 0;
        pExpHeapHd->mbUsedList.tail = 0;
    }

    return pHeapHd;
}

void *AllocUsedBlockFromFreeBlock(NNSiFndExpHeapHead *pEHHead,
                                  NNSiFndExpHeapMBlockHead *pMBHeadFree, void *mblock, u32 size,
                                  u16 direction) {
    NNSiMemRegion freeRgnT;
    NNSiMemRegion freeRgnB;
    NNSiFndExpHeapMBlockHead *pMBHeadFreePrev;

    GetRegionOfMBlock(&freeRgnT, pMBHeadFree);
    freeRgnB.end = freeRgnT.end;
    freeRgnB.start = AddU32ToPtr(mblock, size);
    freeRgnT.end = SubU32ToPtr(mblock, sizeof(NNSiFndExpHeapMBlockHead));

    pMBHeadFreePrev = RemoveMBlock(&pEHHead->mbFreeList, pMBHeadFree);

    if (GetOffsetFromPtr(freeRgnT.start, freeRgnT.end) < sizeof(NNSiFndExpHeapMBlockHead)) {
        freeRgnT.end = freeRgnT.start;
    } else {
        pMBHeadFreePrev =
            InsertMBlock(&pEHHead->mbFreeList, InitFreeMBlock(&freeRgnT), pMBHeadFreePrev);
    }

    if (GetOffsetFromPtr(freeRgnB.start, freeRgnB.end) < sizeof(NNSiFndExpHeapMBlockHead)) {
        freeRgnB.start = freeRgnB.end;
    } else {
        (void)InsertMBlock(&pEHHead->mbFreeList, InitFreeMBlock(&freeRgnB), pMBHeadFreePrev);
    }

    FillAllocMemory(GetHeapHeadPtrFromExpHeapHead(pEHHead), freeRgnT.end,
                    GetOffsetFromPtr(freeRgnT.end, freeRgnB.start));

    {
        NNSiFndExpHeapMBlockHead *pMBHeadNewUsed;
        NNSiMemRegion region;

        region.start = SubU32ToPtr(mblock, sizeof(NNSiFndExpHeapMBlockHead));
        region.end = freeRgnB.start;

        pMBHeadNewUsed = InitMBlock(&region, MBLOCK_USED_SIGNATURE);
        SetAllocDirForMBlock(pMBHeadNewUsed, direction);
        SetAlignmentForMBlock(pMBHeadNewUsed, (u16)GetOffsetFromPtr(freeRgnT.end, pMBHeadNewUsed));
        SetGroupIDForMBlock(pMBHeadNewUsed, pEHHead->groupID);
        AppendMBlock(&pEHHead->mbUsedList, pMBHeadNewUsed);
    }

    return mblock;
}

void *AllocFromHead(NNSiFndHeapHead *pHeapHd, u32 size, int alignment) {
    NNSiFndExpHeapHead *pExpHeapHd = GetExpHeapHeadPtrFromHeapHead(pHeapHd);
    const int bAllocFirst = GetAllocMode(pExpHeapHd) == 0;

    NNSiFndExpHeapMBlockHead *pMBlkHd = 0;
    NNSiFndExpHeapMBlockHead *pMBlkHdFound = 0;
    u32 foundSize = MBLOCK_NO_SIZE;
    void *foundMBlock = 0;

    for (pMBlkHd = pExpHeapHd->mbFreeList.head; pMBlkHd; pMBlkHd = pMBlkHd->pMBHeadNext) {
        void *const mblock = GetMemPtrForMBlock(pMBlkHd);
        void *const reqMBlock = NNSi_FndRoundUpPtr(mblock, alignment);
        const u32 offset = GetOffsetFromPtr(mblock, reqMBlock);

        if (pMBlkHd->blockSize >= size + offset && foundSize > pMBlkHd->blockSize) {
            pMBlkHdFound = pMBlkHd;
            foundSize = pMBlkHd->blockSize;
            foundMBlock = reqMBlock;

            if (bAllocFirst || foundSize == size) {
                break;
            }
        }
    }

    if (!pMBlkHdFound) {
        return 0;
    }

    return AllocUsedBlockFromFreeBlock(pExpHeapHd, pMBlkHdFound, foundMBlock, size, 0);
}

void *AllocFromTail(NNSiFndHeapHead *pHeapHd, u32 size, int alignment) {
    NNSiFndExpHeapHead *pExpHeapHd = GetExpHeapHeadPtrFromHeapHead(pHeapHd);
    const int bAllocFirst = GetAllocMode(pExpHeapHd) == 0;

    NNSiFndExpHeapMBlockHead *pMBlkHd = 0;
    NNSiFndExpHeapMBlockHead *pMBlkHdFound = 0;
    u32 foundSize = MBLOCK_NO_SIZE;
    void *foundMBlock = 0;

    for (pMBlkHd = pExpHeapHd->mbFreeList.tail; pMBlkHd; pMBlkHd = pMBlkHd->pMBHeadPrev) {
        void *const mblock = GetMemPtrForMBlock(pMBlkHd);
        void *const mblockEnd = AddU32ToPtr(mblock, pMBlkHd->blockSize);
        void *const reqMBlock = NNSi_FndRoundDownPtr(SubU32ToPtr(mblockEnd, size), alignment);

        if (ComparePtr(reqMBlock, mblock) >= 0 && foundSize > pMBlkHd->blockSize) {
            pMBlkHdFound = pMBlkHd;
            foundSize = pMBlkHd->blockSize;
            foundMBlock = reqMBlock;

            if (bAllocFirst || foundSize == size) {
                break;
            }
        }
    }

    if (!pMBlkHdFound) {
        return 0;
    }

    return AllocUsedBlockFromFreeBlock(pExpHeapHd, pMBlkHdFound, foundMBlock, size, 1);
}

int RecycleRegion(NNSiFndExpHeapHead *pEHHead, const NNSiMemRegion *pRegion) {
    NNSiFndExpHeapMBlockHead *pBlkPrFree = 0;
    NNSiMemRegion freeRgn = *pRegion;

    {
        NNSiFndExpHeapMBlockHead *pBlk;

        for (pBlk = pEHHead->mbFreeList.head; pBlk; pBlk = pBlk->pMBHeadNext) {
            if (pBlk < pRegion->start) {
                pBlkPrFree = pBlk;
                continue;
            }

            if (pBlk == pRegion->end) {
                freeRgn.end = GetMBlockEndAddr(pBlk);
                (void)RemoveMBlock(&pEHHead->mbFreeList, pBlk);
            }
            break;
        }
    }

    if (pBlkPrFree && GetMBlockEndAddr(pBlkPrFree) == pRegion->start) {
        freeRgn.start = pBlkPrFree;
        pBlkPrFree = RemoveMBlock(&pEHHead->mbFreeList, pBlkPrFree);
    }

    if (GetOffsetFromPtr(freeRgn.start, freeRgn.end) < sizeof(NNSiFndExpHeapMBlockHead)) {
        return 0;
    }

    (void)InsertMBlock(&pEHHead->mbFreeList, InitFreeMBlock(&freeRgn), pBlkPrFree);

    return 1;
}

NNSFndHeapHandle NNS_FndCreateExpHeapEx(void *startAddress, u32 size, u16 optFlag) {
    void *endAddress;

    endAddress = NNSi_FndRoundDownPtr(AddU32ToPtr(startAddress, size), MIN_ALIGNMENT);
    startAddress = NNSi_FndRoundUpPtr(startAddress, MIN_ALIGNMENT);

    if (NNSiGetUIntPtr(startAddress) > NNSiGetUIntPtr(endAddress) ||
        GetOffsetFromPtr(startAddress, endAddress) <
            sizeof(NNSiFndHeapHead) + sizeof(NNSiFndExpHeapHead) +
                sizeof(NNSiFndExpHeapMBlockHead) + MIN_ALIGNMENT) {
        return 0;
    }

    {
        NNSiFndHeapHead *pHeapHd = InitExpHeap(startAddress, endAddress, optFlag);
        return pHeapHd;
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
        memory = AllocFromHead(heap, size, alignment);
    } else {
        memory = AllocFromTail(heap, size, -alignment);
    }

    return memory;
}

u32 NNS_FndResizeForMBlockExpHeap(NNSFndHeapHandle heap, void *memBlock, u32 size) {
    NNSiFndExpHeapHead *pEHHead;
    NNSiFndExpHeapMBlockHead *pMBHead;

    pEHHead = GetExpHeapHeadPtrFromHandle(heap);
    pMBHead = GetMBlockHeadPtr(memBlock);

    size = NNSi_FndRoundUp(size, MIN_ALIGNMENT);
    if (size == pMBHead->blockSize) {
        return size;
    }

    if (size > pMBHead->blockSize) {
        void *crUsedEnd = GetMBlockEndAddr(pMBHead);
        NNSiFndExpHeapMBlockHead *block;

        for (block = pEHHead->mbFreeList.head; block; block = block->pMBHeadNext) {
            if (block == crUsedEnd) {
                break;
            }
        }

        if (!block ||
            size > pMBHead->blockSize + sizeof(NNSiFndExpHeapMBlockHead) + block->blockSize) {
            return 0;
        }

        {
            NNSiMemRegion rgnNewFree;
            void *oldFreeStart;
            NNSiFndExpHeapMBlockHead *nextBlockPrev;

            GetRegionOfMBlock(&rgnNewFree, block);
            nextBlockPrev = RemoveMBlock(&pEHHead->mbFreeList, block);

            oldFreeStart = rgnNewFree.start;
            rgnNewFree.start = AddU32ToPtr(memBlock, size);

            if (GetOffsetFromPtr(rgnNewFree.start, rgnNewFree.end) <
                sizeof(NNSiFndExpHeapMBlockHead)) {
                rgnNewFree.start = rgnNewFree.end;
            }

            pMBHead->blockSize = GetOffsetFromPtr(memBlock, rgnNewFree.start);

            if (GetOffsetFromPtr(rgnNewFree.start, rgnNewFree.end) >=
                sizeof(NNSiFndExpHeapMBlockHead)) {
                (void)InsertMBlock(&pEHHead->mbFreeList, InitFreeMBlock(&rgnNewFree),
                                   nextBlockPrev);
            }

            FillAllocMemory(heap, oldFreeStart, GetOffsetFromPtr(oldFreeStart, rgnNewFree.start));
        }
    } else {
        NNSiMemRegion rgnNewFree;
        const u32 oldBlockSize = pMBHead->blockSize;

        rgnNewFree.start = AddU32ToPtr(memBlock, size);
        rgnNewFree.end = GetMBlockEndAddr(pMBHead);

        pMBHead->blockSize = size;

        if (!RecycleRegion(pEHHead, &rgnNewFree)) {
            pMBHead->blockSize = oldBlockSize;
        }
    }

    return pMBHead->blockSize;
}

void NNS_FndFreeToExpHeap(NNSFndHeapHandle heap, void *memBlock) {
    NNSiFndHeapHead *pHeapHd = heap;
    NNSiFndExpHeapHead *pExpHeapHd = GetExpHeapHeadPtrFromHandle(pHeapHd);
    NNSiFndExpHeapMBlockHead *pMBHead = GetMBlockHeadPtr(memBlock);
    NNSiMemRegion region;

    GetRegionOfMBlock(&region, pMBHead);
    (void)RemoveMBlock(&pExpHeapHd->mbUsedList, pMBHead);
    (void)RecycleRegion(pExpHeapHd, &region);
}

u32 NNS_FndGetTotalFreeSizeForExpHeap(NNSFndHeapHandle heap) {
    u32 sumSize = 0;
    NNSiFndExpHeapHead *pEHHead = GetExpHeapHeadPtrFromHandle(heap);
    NNSiFndExpHeapMBlockHead *pMBHead;

    for (pMBHead = pEHHead->mbFreeList.head; pMBHead; pMBHead = pMBHead->pMBHeadNext) {
        sumSize += pMBHead->blockSize;
    }

    return sumSize;
}

u32 NNS_FndGetAllocatableSizeForExpHeapEx(NNSFndHeapHandle heap, int alignment) {
    alignment = abs(alignment);

    {
        NNSiFndExpHeapHead *pEHHead = GetExpHeapHeadPtrFromHandle(heap);
        u32 maxSize = 0;
        u32 offsetMin = MBLOCK_NO_SIZE;
        NNSiFndExpHeapMBlockHead *pMBlkHd;

        for (pMBlkHd = pEHHead->mbFreeList.head; pMBlkHd; pMBlkHd = pMBlkHd->pMBHeadNext) {
            void *baseAddress = NNSi_FndRoundUpPtr(GetMemPtrForMBlock(pMBlkHd), alignment);

            if (NNSiGetUIntPtr(baseAddress) < NNSiGetUIntPtr(GetMBlockEndAddr(pMBlkHd))) {
                const u32 blockSize = GetOffsetFromPtr(baseAddress, GetMBlockEndAddr(pMBlkHd));
                const u32 offset = GetOffsetFromPtr(GetMemPtrForMBlock(pMBlkHd), baseAddress);

                if (maxSize < blockSize || (maxSize == blockSize && offsetMin > offset)) {
                    maxSize = blockSize;
                    offsetMin = offset;
                }
            }
        }

        return maxSize;
    }
}

u16 NNS_FndSetGroupIDForExpHeap(NNSFndHeapHandle heap, u32 groupID) {
    NNSiFndExpHeapHead *pEHHead = GetExpHeapHeadPtrFromHandle(heap);
    u16 oldGroupID = pEHHead->groupID;
    pEHHead->groupID = groupID;

    return oldGroupID;
}

u16 NNS_FndGetGroupIDForExpHeap(NNSFndHeapHandle heap) {
    return GetExpHeapHeadPtrFromHandle(heap)->groupID;
}

void NNS_FndVisitAllocatedForExpHeap(NNSFndHeapHandle heap, NNSFndHeapVisitor visitor,
                                     u32 userParam) {
    NNSiFndExpHeapMBlockHead *pMBHead = GetExpHeapHeadPtrFromHandle(heap)->mbUsedList.head;

    while (pMBHead) {
        NNSiFndExpHeapMBlockHead *pMBHeadNext = pMBHead->pMBHeadNext;
        (*visitor)(GetMemPtrForMBlock(pMBHead), heap, userParam);
        pMBHead = pMBHeadNext;
    }
}

u32 NNS_FndGetSizeForMBlockExpHeap(const void *memBlock) {
    return GetMBlockHeadCPtr(memBlock)->blockSize;
}
}
