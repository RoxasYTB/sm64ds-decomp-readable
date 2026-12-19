//cpp
/* DMA transfers (the Nitro SDK's mi_dma.c), in arm9 .text.
 *
 * pret's pokediamond MI_dma.c defines, after the MIi_DmaSetParams family,
 * MI_DmaFill32, MI_DmaCopy32, MI_DmaCopy16, MI_DmaFill32Async,
 * MI_DmaCopy32Async, MI_WaitDma and MI_StopDma in this order, with the
 * functions this game never calls left out. mwccarm emits the bodies in
 * reverse, so MI_StopDma is lowest and MI_DmaFill32 highest.
 *
 * The SetParams functions live in ITCM: MIi_DmaSetParams and
 * MIi_DmaSetParams_wait, which the synchronous copies call; both
 * mask interrupts, and _wait adds the two dummy DMA0SAD reads.
 *
 * This SDK is older than pret's: MI_WaitDma only spins on the enable bit,
 * and MI_StopDma has no DMA0 workaround.
 */
#include "types.h"
#include "nitro/hw/registers.h"
#include "nitro/os/system.h"
#include "nitro/os/interrupt.h"
#include "nitro/mi/dma.h"

#define MI_DMA_CNT_TIMING_REPEAT_MASK 0x3a00 /* start timing bits 11-13 and repeat bit 9 */
#define MI_DMA_CNT_ENABLE             0x8000 /* the channel enable bit */
#define MI_DMA_CH_HALFWORDS           6      /* halfwords of registers per channel: SAD, DAD, CNT */
#define MI_DMA_CNT_HI_INDEX           5      /* the high halfword of the control word */

#define MI_CNT_SRC_FIX DMA_CONTROL_SRC_FIXED
#define MI_CNT_32BIT DMA_CONTROL_32_BIT
#define MI_CNT_IRQ (1u << 30)
#define MI_CNT_ENABLE DMA_CONTROL_ENABLE

extern "C" {

/* in ITCM */
extern void MIi_DmaSetParams_wait(u32 dmaNo, u32 src, u32 dest, u32 ctrl);

void MI_DmaFill32(u32 dmaNo, void *dest, u32 data, u32 size) {
    vu32 *dmaCntp;
    vu32 *fillReg;

    if (size == 0)
        return;

    dmaCntp = REG_DMA_CNT_PTR(dmaNo);
    while (*dmaCntp & MI_CNT_ENABLE)
        ;

    fillReg = (vu32 *)REG_DMA_FILL_ADDR(dmaNo);
    *fillReg = data;
    MIi_DmaSetParams_wait(dmaNo, (u32)fillReg, (u32)dest,
                          (size >> 2) | MI_CNT_ENABLE | MI_CNT_32BIT | MI_CNT_SRC_FIX);

    while (*dmaCntp & MI_CNT_ENABLE)
        ;
}

void MI_DmaCopy32(u32 dmaNo, const void *src, void *dest, u32 size) {
    vu32 *dmaCntp;

    if (size == 0)
        return;

    dmaCntp = REG_DMA_CNT_PTR(dmaNo);
    while (*dmaCntp & MI_CNT_ENABLE)
        ;

    MIi_DmaSetParams_wait(dmaNo, (u32)src, (u32)dest, (size >> 2) | MI_CNT_ENABLE | MI_CNT_32BIT);

    while (*dmaCntp & MI_CNT_ENABLE)
        ;
}

void MI_DmaCopy16(u32 dmaNo, const void *src, void *dest, u32 size) {
    vu32 *dmaCntp;

    if (size == 0)
        return;

    dmaCntp = REG_DMA_CNT_PTR(dmaNo);
    while (*dmaCntp & MI_CNT_ENABLE)
        ;

    MIi_DmaSetParams_wait(dmaNo, (u32)src, (u32)dest, (size >> 1) | MI_CNT_ENABLE);

    while (*dmaCntp & MI_CNT_ENABLE)
        ;
}

void MI_DmaFill32Async(u32 dmaNo, void *dest, u32 data, u32 size, MIDmaCallback callback,
                       void *arg) {
    if (size == 0) {
        if (callback)
            callback(arg);
        return;
    }

    MI_WaitDma(dmaNo);
    if (callback) {
        OSi_EnterDmaCallback(dmaNo, callback, arg);
        vu32 *fillReg = (vu32 *)REG_DMA_FILL_ADDR(dmaNo);
        *fillReg = data;
        MIi_DmaSetParams(dmaNo, (u32)fillReg, (u32)dest,
                         (size >> 2) | MI_CNT_ENABLE | MI_CNT_IRQ | MI_CNT_32BIT | MI_CNT_SRC_FIX);
    } else {
        vu32 *fillReg = (vu32 *)REG_DMA_FILL_ADDR(dmaNo);
        *fillReg = data;
        MIi_DmaSetParams(dmaNo, (u32)fillReg, (u32)dest,
                         (size >> 2) | MI_CNT_ENABLE | MI_CNT_32BIT | MI_CNT_SRC_FIX);
    }
}

void MI_DmaCopy32Async(u32 dmaNo, const void *src, void *dest, u32 size, MIDmaCallback callback,
                       void *arg) {
    if (size == 0) {
        if (callback)
            callback(arg);
        return;
    }

    MI_WaitDma(dmaNo);
    if (callback) {
        OSi_EnterDmaCallback(dmaNo, callback, arg);
        MIi_DmaSetParams(dmaNo, (u32)src, (u32)dest,
                         (size >> 2) | MI_CNT_ENABLE | MI_CNT_IRQ | MI_CNT_32BIT);
    } else {
        MIi_DmaSetParams(dmaNo, (u32)src, (u32)dest, (size >> 2) | MI_CNT_ENABLE | MI_CNT_32BIT);
    }
}

void MI_WaitDma(u32 dmaNo) {
    vu32 *dmaCntp = REG_DMA_CNT_PTR(dmaNo);

    while (*dmaCntp & MI_CNT_ENABLE)
        ;
}

/* Clears the channel's timing and repeat bits, then its enable bit, and
 * reads the control register twice while the channel winds down. */
void MI_StopDma(u32 dmaNo) {
    OSIntrMode enabled = OS_DisableInterrupts();
    vu16 *dmaCntp = &((vu16 *)REG_DMA_BASE)[dmaNo * MI_DMA_CH_HALFWORDS + MI_DMA_CNT_HI_INDEX];

    *dmaCntp &= ~MI_DMA_CNT_TIMING_REPEAT_MASK;
    *dmaCntp &= ~MI_DMA_CNT_ENABLE;
    (void)*dmaCntp;
    (void)*dmaCntp;

    OS_RestoreInterrupts(enabled);
}
}
