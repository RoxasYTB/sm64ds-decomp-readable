#ifndef NITRO_OS_INTERRUPT_H
#define NITRO_OS_INTERRUPT_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef u32 OSIrqMask;

#define OS_IE_V_BLANK (1UL << 0)
#define OS_IE_H_BLANK (1UL << 1)
#define OS_IE_V_COUNT (1UL << 2)
#define OS_IE_TIMER0 (1UL << 3)
#define OS_IE_TIMER1 (1UL << 4)
#define OS_IE_TIMER2 (1UL << 5)
#define OS_IE_TIMER3 (1UL << 6)
#define OS_IE_SIO (1UL << 7)
#define OS_IE_DMA0 (1UL << 8)
#define OS_IE_DMA1 (1UL << 9)
#define OS_IE_DMA2 (1UL << 10)
#define OS_IE_DMA3 (1UL << 11)
#define OS_IE_KEY (1UL << 12)
#define OS_IE_CARTRIDGE (1UL << 13)
#define OS_IE_SUBP (1UL << 16)
#define OS_IE_SPFIFO_SEND (1UL << 17)
#define OS_IE_SPFIFO_RECV (1UL << 18)
#define OS_IE_CARD_DATA (1UL << 19)
#define OS_IE_CARD_IREQ (1UL << 20)
#define OS_IE_GXFIFO (1UL << 21)

#define OS_IRQ_TABLE_MAX 22

#define OSi_IRQCALLBACK_NO_DMA0   0
#define OSi_IRQCALLBACK_NO_DMA1   1
#define OSi_IRQCALLBACK_NO_DMA2   2
#define OSi_IRQCALLBACK_NO_DMA3   3
#define OSi_IRQCALLBACK_NO_TIMER0 4
#define OSi_IRQCALLBACK_NO_TIMER1 5
#define OSi_IRQCALLBACK_NO_TIMER2 6
#define OSi_IRQCALLBACK_NO_TIMER3 7
#define OSi_IRQCALLBACK_NUM       (7 + 1)

typedef void (*OSIrqFunction)(void);

typedef struct OSIrqCallbackInfo {
    void (*irq_handler)(void*);
    u32 enable;
    void* arg;
} OSIrqCallbackInfo;

extern OSIrqFunction OS_IRQTable[];
extern OSIrqCallbackInfo OSi_IrqCallbackInfo[OSi_IRQCALLBACK_NUM];

void OS_InitIrqTable(void);
void OS_SetIrqFunction(OSIrqMask, OSIrqFunction);
OSIrqFunction OS_GetIrqFunction(OSIrqMask);
OSIrqMask OS_SetIrqMask(OSIrqMask);
OSIrqMask OS_EnableIrqMask(OSIrqMask);
OSIrqMask OS_DisableIrqMask(OSIrqMask);
OSIrqMask OS_ResetRequestIrqMask(OSIrqMask);
void OSi_EnterDmaCallback(u32, void (*)(void*), void*);
void OSi_EnterTimerCallback(u32, void (*)(void*), void*);

void OS_IrqDummy(void);
void OSi_IrqCallback(s32);
void OSi_IrqDma0(void);
void OSi_IrqDma1(void);
void OSi_IrqDma2(void);
void OSi_IrqDma3(void);
void OSi_IrqTimer0(void);
void OSi_IrqTimer1(void);
void OSi_IrqTimer2(void);
void OSi_IrqTimer3(void);

void OS_IrqHandler(void);

#ifdef __cplusplus
}
#endif

#endif
