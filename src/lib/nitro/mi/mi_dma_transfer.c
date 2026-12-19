#include "base_types.h"
#include "nitro/hw/io_registers.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_interrupts.h"
#include "nitro/mi/mi_dma_transfer.h"

#define MI_DMA_CNT_TIMING_REPEAT_MASK 0x3a00
#define MI_DMA_CNT_ENABLE             0x8000
#define MI_DMA_CH_HALFWORDS           6
#define MI_DMA_CNT_HI_INDEX           5

#define MI_CNT_SRC_FIX DMA_CONTROL_SRC_FIXED
#define MI_CNT_32BIT DMA_CONTROL_32_BIT
#define MI_CNT_IRQ (1u << 30)
#define MI_CNT_ENABLE DMA_CONTROL_ENABLE

extern void MIi_DmaSetParams_wait(u32 dmaNo, u32 src, u32 dest, u32 ctrl);

void MI_DmaFill32(u32 dmaNo, void* dest, u32 data, u32 byte_size)
{
    vu32* dma_cntp;
    vu32* fill_reg;

    if (byte_size == 0)
        return;

    dma_cntp = REG_DMA_CNT_PTR(dmaNo);
    while (*dma_cntp & MI_CNT_ENABLE)
        ;

    fill_reg = (vu32*)REG_DMA_FILL_ADDR(dmaNo);
    *fill_reg = data;
    MIi_DmaSetParams_wait(
            dmaNo, (u32)fill_reg, (u32)dest, (byte_size >> 2) | MI_CNT_ENABLE | MI_CNT_32BIT | MI_CNT_SRC_FIX
    );

    while (*dma_cntp & MI_CNT_ENABLE)
        ;
}

void MI_DmaCopy32(u32 dmaNo, const void* src, void* dest, u32 byte_size)
{
    vu32* dma_cntp;

    if (byte_size == 0)
        return;

    dma_cntp = REG_DMA_CNT_PTR(dmaNo);
    while (*dma_cntp & MI_CNT_ENABLE)
        ;

    MIi_DmaSetParams_wait(dmaNo, (u32)src, (u32)dest, (byte_size >> 2) | MI_CNT_ENABLE | MI_CNT_32BIT);

    while (*dma_cntp & MI_CNT_ENABLE)
        ;
}

void MI_DmaCopy16(u32 dmaNo, const void* src, void* dest, u32 byte_size)
{
    vu32* dma_cntp;

    if (byte_size == 0)
        return;

    dma_cntp = REG_DMA_CNT_PTR(dmaNo);
    while (*dma_cntp & MI_CNT_ENABLE)
        ;

    MIi_DmaSetParams_wait(dmaNo, (u32)src, (u32)dest, (byte_size >> 1) | MI_CNT_ENABLE);

    while (*dma_cntp & MI_CNT_ENABLE)
        ;
}

void MI_DmaFill32Async(u32 dmaNo, void* dest, u32 data, u32 byte_size, MIDmaCallback callback, void* argument)
{
    if (byte_size == 0) {
        if (callback)
            callback(argument);
        return;
    }

    MI_WaitDma(dmaNo);
    if (callback) {
        OSi_EnterDmaCallback(dmaNo, callback, argument);
        vu32* fill_reg = (vu32*)REG_DMA_FILL_ADDR(dmaNo);
        *fill_reg = data;
        MIi_DmaSetParams(
                dmaNo,
                (u32)fill_reg,
                (u32)dest,
                (byte_size >> 2) | MI_CNT_ENABLE | MI_CNT_IRQ | MI_CNT_32BIT | MI_CNT_SRC_FIX
        );
    } else {
        vu32* fill_reg = (vu32*)REG_DMA_FILL_ADDR(dmaNo);
        *fill_reg = data;
        MIi_DmaSetParams(
                dmaNo, (u32)fill_reg, (u32)dest, (byte_size >> 2) | MI_CNT_ENABLE | MI_CNT_32BIT | MI_CNT_SRC_FIX
        );
    }
}

void MI_DmaCopy32Async(u32 dmaNo, const void* src, void* dest, u32 byte_size, MIDmaCallback callback, void* argument)
{
    if (byte_size == 0) {
        if (callback)
            callback(argument);
        return;
    }

    MI_WaitDma(dmaNo);
    if (callback) {
        OSi_EnterDmaCallback(dmaNo, callback, argument);
        MIi_DmaSetParams(dmaNo, (u32)src, (u32)dest, (byte_size >> 2) | MI_CNT_ENABLE | MI_CNT_IRQ | MI_CNT_32BIT);
    } else {
        MIi_DmaSetParams(dmaNo, (u32)src, (u32)dest, (byte_size >> 2) | MI_CNT_ENABLE | MI_CNT_32BIT);
    }
}

void MI_WaitDma(u32 dmaNo)
{
    vu32* dma_cntp = REG_DMA_CNT_PTR(dmaNo);

    while (*dma_cntp & MI_CNT_ENABLE)
        ;
}

void MI_StopDma(u32 dmaNo)
{
    OSIntrMode enabled = OS_DisableInterrupts();
    vu16* dma_cntp = &((vu16*)REG_DMA_BASE)[dmaNo * MI_DMA_CH_HALFWORDS + MI_DMA_CNT_HI_INDEX];

    *dma_cntp &= ~MI_DMA_CNT_TIMING_REPEAT_MASK;
    *dma_cntp &= ~MI_DMA_CNT_ENABLE;
    (void)*dma_cntp;
    (void)*dma_cntp;

    OS_RestoreInterrupts(enabled);
}
