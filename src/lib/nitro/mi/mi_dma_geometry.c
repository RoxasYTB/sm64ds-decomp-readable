#include "base_types.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_interrupts.h"
#include "nitro/mi/mi_dma_transfer.h"
#include "nitro/gx/gx_3d_engine.h"
#include "nitro/hw/io_registers.h"

#define GXSTAT_FIFO_COND_SHIFT 30
#define GXSTAT_FIFO_COND_MASK  0xc0000000

#define MIi_GX_LENGTH_ONCE 0x1d8

#define MI_CNT_SEND32(size) (0x84400000 | ((size) >> 2))
#define MI_CNT_SEND32_IF(size) (0xc4400000 | ((size) >> 2))

typedef struct MIiGXDmaParams {
    int isBusy;
    u32 dmaNo;
    u32 src;
    u32 length;
    MIDmaCallback callback;
    void *arg;
    u32 fifoCond;
    OSIrqFunction fifoFunc;
} MIiGXDmaParams;

static inline void MIi_CallCallback(MIDmaCallback callback, void *arg) {
    if (callback)
        callback(arg);
}

MIiGXDmaParams MIi_GXDmaParams;

void MIi_FIFOCallback(void);
void MIi_DMACallback(void *arg);

void MI_SendGXCommandAsync(u32 dmaNo, const void *src, u32 commandLength, MIDmaCallback callback,
                           void *arg) {
    if (!commandLength) {
        MIi_CallCallback(callback, arg);
        return;
    }

    while (MIi_GXDmaParams.isBusy) {
    }

    while (!((REG_GXSTAT & REG_G3X_GXSTAT_FIFO_MASK) >> REG_G3X_GXSTAT_FIFO_SHIFT & GX_FIFOSTAT_UNDERHALF)) {
    }

    MIi_GXDmaParams.isBusy = 1;
    MIi_GXDmaParams.dmaNo = dmaNo;
    MIi_GXDmaParams.src = (u32)src;
    MIi_GXDmaParams.length = commandLength;
    MIi_GXDmaParams.callback = callback;
    MIi_GXDmaParams.arg = arg;

    MI_WaitDma(dmaNo);
    {
        OSIntrMode lastIntrMode = OS_DisableInterrupts();

        MIi_GXDmaParams.fifoCond = (REG_GXSTAT & GXSTAT_FIFO_COND_MASK) >> GXSTAT_FIFO_COND_SHIFT;
        MIi_GXDmaParams.fifoFunc = OS_GetIrqFunction(OS_IE_GXFIFO);

        REG_GXSTAT = (REG_GXSTAT & ~GXSTAT_FIFO_COND_MASK) | (GX_FIFOINTR_COND_UNDERHALF << GXSTAT_FIFO_COND_SHIFT);
        OS_SetIrqFunction(OS_IE_GXFIFO, MIi_FIFOCallback);
        OS_EnableIrqMask(OS_IE_GXFIFO);

        MIi_FIFOCallback();

        OS_RestoreInterrupts(lastIntrMode);
    }
}

void MIi_FIFOCallback(void) {
    if (!MIi_GXDmaParams.length)
        return;

    u32 length = (MIi_GXDmaParams.length >= MIi_GX_LENGTH_ONCE) ? MIi_GX_LENGTH_ONCE
                                                                : MIi_GXDmaParams.length;
    u32 src = MIi_GXDmaParams.src;

    MIi_GXDmaParams.length -= length;
    MIi_GXDmaParams.src += length;

    if (!MIi_GXDmaParams.length) {
        OSi_EnterDmaCallback(MIi_GXDmaParams.dmaNo, MIi_DMACallback, 0);
        MIi_DmaSetParams(MIi_GXDmaParams.dmaNo, src, REG_GXFIFO_ADDR, MI_CNT_SEND32_IF(length));
        OS_ResetRequestIrqMask(OS_IE_GXFIFO);
    } else {
        MIi_DmaSetParams(MIi_GXDmaParams.dmaNo, src, REG_GXFIFO_ADDR, MI_CNT_SEND32(length));
        OS_ResetRequestIrqMask(OS_IE_GXFIFO);
    }
}

void MIi_DMACallback(void *arg) {
    OS_DisableIrqMask(OS_IE_GXFIFO);

    REG_GXSTAT = (MIi_GXDmaParams.fifoCond << 30) | (REG_GXSTAT & ~GXSTAT_FIFO_COND_MASK);
    OS_SetIrqFunction(OS_IE_GXFIFO, MIi_GXDmaParams.fifoFunc);

    MIi_GXDmaParams.isBusy = 0;

    MIi_CallCallback(MIi_GXDmaParams.callback, MIi_GXDmaParams.arg);
}
