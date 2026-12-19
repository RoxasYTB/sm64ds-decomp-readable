#include "nnsys/fnd/nns_foundation.h"
#include "msl/msl_stdlib.h"
#include "nitro/mi/mi_memory_ops.h"

#define HEAP_OPT_SHIFT 0
#define HEAP_OPT_BITS  8

#define MIN_ALIGNMENT 4

#define NNSi_FndRoundUp(value, alignment) (((value) + (alignment - 1)) & ~(alignment - 1))
#define NNSi_FndRoundUpPtr(ptr, alignment) ((void *)NNSi_FndRoundUp(NNSiGetUIntPtr(ptr), alignment))
#define NNSi_FndRoundDown(value, alignment) ((value) & ~(alignment - 1))
#define NNSi_FndRoundDownPtr(ptr, alignment) ((void *)NNSi_FndRoundDown(NNSiGetUIntPtr(ptr), alignment))

#define NNSi_FndGetBitValue(data, st, bits) (((data) >> (st)) & ((1 << (bits)) - 1))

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
    return (u16)NNSi_FndGetBitValue(pHeapHd->attribute, HEAP_OPT_SHIFT, HEAP_OPT_BITS);
}

static inline void FillAllocMemory(NNSiFndHeapHead *pHeapHd, void *address, u32 size) {
    if (GetOptForHeap(pHeapHd) & 1) {
        volatile int fill = 0;
        MI_CpuFill32(address, fill, size);
    }
}

static inline NNSiFndFrmHeapHead *GetFrmHeapHeadPtrFromHeapHead(NNSiFndHeapHead *pHHead) {
    return (NNSiFndFrmHeapHead *)AddU32ToPtr(pHHead, sizeof(NNSiFndHeapHead));
}

static inline NNSiFndHeapHead *GetHeapHeadPtrFromFrmHeapHead(NNSiFndFrmHeapHead *pFrmHeapHd) {
    return (NNSiFndHeapHead *)SubU32ToPtr(pFrmHeapHd, sizeof(NNSiFndHeapHead));
}

extern "C" NNSiFndHeapHead *InitFrameHeap(void *startAddress, void *endAddress, u16 optFlag) {
    NNSiFndHeapHead *pHeapHd = (NNSiFndHeapHead *)startAddress;
    NNSiFndFrmHeapHead *pFrmHeapHd = GetFrmHeapHeadPtrFromHeapHead(pHeapHd);

    NNSi_FndInitHeapHead(pHeapHd, 0x46524d48,
                         AddU32ToPtr(pFrmHeapHd, sizeof(NNSiFndFrmHeapHead)), endAddress, optFlag);

    pFrmHeapHd->headAllocator = pHeapHd->heapStart;
    pFrmHeapHd->tailAllocator = pHeapHd->heapEnd;

    pFrmHeapHd->pState = 0;

    return pHeapHd;
}

void *AllocFromHead(NNSiFndFrmHeapHead *pFrmHeapHd, u32 size, int alignment) {
    void *newBlock = NNSi_FndRoundUpPtr(pFrmHeapHd->headAllocator, alignment);
    void *endAddress = AddU32ToPtr(newBlock, size);

    if (NNSiGetUIntPtr(endAddress) > NNSiGetUIntPtr(pFrmHeapHd->tailAllocator)) {
        return 0;
    }

    FillAllocMemory(GetHeapHeadPtrFromFrmHeapHead(pFrmHeapHd), pFrmHeapHd->headAllocator,
                    GetOffsetFromPtr(pFrmHeapHd->headAllocator, endAddress));

    pFrmHeapHd->headAllocator = endAddress;

    return newBlock;
}

void *AllocFromTail(NNSiFndFrmHeapHead *pFrmHeapHd, u32 size, int alignment) {
    void *newBlock = NNSi_FndRoundDownPtr(SubU32ToPtr(pFrmHeapHd->tailAllocator, size), alignment);

    if (NNSiGetUIntPtr(newBlock) < NNSiGetUIntPtr(pFrmHeapHd->headAllocator)) {
        return 0;
    }

    FillAllocMemory(GetHeapHeadPtrFromFrmHeapHead(pFrmHeapHd), newBlock,
                    GetOffsetFromPtr(newBlock, pFrmHeapHd->tailAllocator));

    pFrmHeapHd->tailAllocator = newBlock;

    return newBlock;
}

extern "C" {
void FreeHead(NNSiFndHeapHead *pHeapHd) {
    NNSiFndFrmHeapHead *pFrmHeapHd = GetFrmHeapHeadPtrFromHeapHead(pHeapHd);

    pFrmHeapHd->headAllocator = pHeapHd->heapStart;
    pFrmHeapHd->pState = 0;
}

void FreeTail(NNSiFndHeapHead *pHeapHd) {
    NNSiFndFrmHeapHead *pFrmHeapHd = GetFrmHeapHeadPtrFromHeapHead(pHeapHd);

    {
        NNSiFndFrmHeapState *pState;
        for (pState = pFrmHeapHd->pState; pState; pState = pState->pPrevState) {
            pState->tailAllocator = pHeapHd->heapEnd;
        }
    }

    pFrmHeapHd->tailAllocator = pHeapHd->heapEnd;
}

NNSFndHeapHandle NNS_FndCreateFrmHeapEx(void *startAddress, u32 size, u16 optFlag) {
    void *endAddress;

    endAddress = NNSi_FndRoundDownPtr(AddU32ToPtr(startAddress, size), MIN_ALIGNMENT);
    startAddress = NNSi_FndRoundUpPtr(startAddress, MIN_ALIGNMENT);

    if (NNSiGetUIntPtr(startAddress) > NNSiGetUIntPtr(endAddress) ||
        GetOffsetFromPtr(startAddress, endAddress) <
            sizeof(NNSiFndHeapHead) + sizeof(NNSiFndFrmHeapHead)) {
        return 0;
    }

    {
        NNSiFndHeapHead *pHHead = InitFrameHeap(startAddress, endAddress, optFlag);
        return pHHead;
    }
}

void NNS_FndDestroyFrmHeap(NNSFndHeapHandle heap) {
    NNSi_FndFinalizeHeap(heap);
}

void *NNS_FndAllocFromFrmHeapEx(NNSFndHeapHandle heap, u32 size, int alignment) {
    void *memory = 0;
    NNSiFndFrmHeapHead *pFrmHeapHd;

    pFrmHeapHd = GetFrmHeapHeadPtrFromHeapHead(heap);

    if (size == 0) {
        size = 1;
    }

    size = NNSi_FndRoundUp(size, MIN_ALIGNMENT);

    if (alignment >= 0) {
        memory = AllocFromHead(pFrmHeapHd, size, alignment);
    } else {
        memory = AllocFromTail(pFrmHeapHd, size, -alignment);
    }

    return memory;
}

void NNS_FndFreeToFrmHeap(NNSFndHeapHandle heap, int mode) {
    if (mode & NNS_FND_FRMHEAP_FREE_HEAD) {
        FreeHead(heap);
    }

    if (mode & NNS_FND_FRMHEAP_FREE_TAIL) {
        FreeTail(heap);
    }
}

u32 NNS_FndGetAllocatableSizeForFrmHeapEx(NNSFndHeapHandle heap, int alignment) {
    alignment = abs(alignment);

    {
        const NNSiFndFrmHeapHead *pFrmHeapHd = GetFrmHeapHeadPtrFromHeapHead(heap);
        const void *block = NNSi_FndRoundUpPtr(pFrmHeapHd->headAllocator, alignment);

        if (NNSiGetUIntPtr(block) > NNSiGetUIntPtr(pFrmHeapHd->tailAllocator)) {
            return 0;
        }

        return GetOffsetFromPtr(block, pFrmHeapHd->tailAllocator);
    }
}

int NNS_FndRecordStateForFrmHeap(NNSFndHeapHandle heap, u32 tagName) {
    {
        NNSiFndFrmHeapHead *pFrmHeapHd = GetFrmHeapHeadPtrFromHeapHead(heap);
        void *oldHeadAllocator = pFrmHeapHd->headAllocator;

        NNSiFndFrmHeapState *pState = (NNSiFndFrmHeapState *)AllocFromHead(
            pFrmHeapHd, sizeof(NNSiFndFrmHeapState), MIN_ALIGNMENT);
        if (!pState) {
            return 0;
        }

        pState->tagName = tagName;
        pState->headAllocator = oldHeadAllocator;
        pState->tailAllocator = pFrmHeapHd->tailAllocator;
        pState->pPrevState = pFrmHeapHd->pState;

        pFrmHeapHd->pState = pState;

        return 1;
    }
}

int NNS_FndFreeByStateToFrmHeap(NNSFndHeapHandle heap, u32 tagName) {
    {
        NNSiFndFrmHeapHead *pFrmHeapHd = GetFrmHeapHeadPtrFromHeapHead(heap);
        NNSiFndFrmHeapState *pState = pFrmHeapHd->pState;

        if (tagName != 0) {
            for (; pState; pState = pState->pPrevState) {
                if (pState->tagName == tagName)
                    break;
            }
        }

        if (!pState) {
            return 0;
        }

        pFrmHeapHd->headAllocator = pState->headAllocator;
        pFrmHeapHd->tailAllocator = pState->tailAllocator;

        pFrmHeapHd->pState = pState->pPrevState;

        return 1;
    }
}

u32 NNS_FndAdjustFrmHeap(NNSFndHeapHandle heap) {
    {
        NNSiFndHeapHead *pHeapHd = heap;
        NNSiFndFrmHeapHead *pFrmHeapHd = GetFrmHeapHeadPtrFromHeapHead(pHeapHd);

        if (0 < GetOffsetFromPtr(pFrmHeapHd->tailAllocator, pHeapHd->heapEnd)) {
            return 0;
        }

        pFrmHeapHd->tailAllocator = pHeapHd->heapEnd = pFrmHeapHd->headAllocator;
        return GetOffsetFromPtr(heap, pHeapHd->heapEnd);
    }
}

u32 NNS_FndResizeForMBlockFrmHeap(NNSFndHeapHandle heap, void *memBlock, u32 newSize) {
    NNSiFndHeapHead *pHeapHd = 0;
    NNSiFndFrmHeapHead *pFrmHeapHd = 0;

    pHeapHd = heap;
    pFrmHeapHd = GetFrmHeapHeadPtrFromHeapHead(pHeapHd);

    if (newSize == 0) {
        newSize = 1;
    }

    newSize = NNSi_FndRoundUp(newSize, MIN_ALIGNMENT);

    {
        const u32 oldSize = GetOffsetFromPtr(memBlock, pFrmHeapHd->headAllocator);
        void *endAddress = AddU32ToPtr(memBlock, newSize);

        if (newSize == oldSize) {
            return newSize;
        }

        if (newSize > oldSize) {
            if (ComparePtr(endAddress, pFrmHeapHd->tailAllocator) > 0) {
                return 0;
            }

            FillAllocMemory(heap, pFrmHeapHd->headAllocator, newSize - oldSize);
        }

        pFrmHeapHd->headAllocator = endAddress;
        return newSize;
    }
}
}
