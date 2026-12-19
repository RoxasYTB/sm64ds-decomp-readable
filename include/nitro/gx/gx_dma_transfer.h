#ifndef PRIVATE_GXDMA_H
#define PRIVATE_GXDMA_H

#include "nitro/mi/mi_memory_ops.h"
#include "nitro/mi/mi_dma_transfer.h"

#define GX_DMA_NOT_USE ((u32)~0)

static inline void GXi_DmaCopy16(u32 dmaNo, const void *src, void *dest, u32 size) {
    if (dmaNo != GX_DMA_NOT_USE) {
        MI_DmaCopy16(dmaNo, src, dest, size);
    } else {
        MI_CpuCopy16(src, dest, size);
    }
}

static inline void GXi_DmaCopy32(u32 dmaNo, const void *src, void *dest, u32 size) {
    if (dmaNo != GX_DMA_NOT_USE) {
        MI_DmaCopy32(dmaNo, src, dest, size);
    } else {
        MI_CpuCopy32(src, dest, size);
    }
}

static inline void GXi_DmaCopy32Async(u32 dmaNo, const void *src, void *dest, u32 size,
                                      MIDmaCallback callback, void *arg) {
    if (dmaNo != GX_DMA_NOT_USE) {
        MI_DmaCopy32Async(dmaNo, src, dest, size, callback, arg);
    } else {
        MI_CpuCopy32(src, dest, size);
    }
}

static inline void GXi_WaitDma(u32 dmaNo) {
    if (dmaNo != GX_DMA_NOT_USE) {
        MI_WaitDma(dmaNo);
    }
}

#endif
