#include "nitro/os/os_interrupts.h"
#include "nitro/os/os_threads.h"
#include "nitro/hw/io_registers.h"

extern OSThreadQueue OSi_IrqThreadQueue;

OSIrqFunction OS_IRQTable[OS_IRQ_TABLE_MAX] = {
    OS_IrqDummy,   OS_IrqDummy, OS_IrqDummy, OSi_IrqTimer0, OSi_IrqTimer1, OSi_IrqTimer2,
    OSi_IrqTimer3, OS_IrqDummy, OSi_IrqDma0, OSi_IrqDma1,   OSi_IrqDma2,   OSi_IrqDma3,
    OS_IrqDummy,   OS_IrqDummy, OS_IrqDummy, OS_IrqDummy,   OS_IrqDummy,   OS_IrqDummy,
    OS_IrqDummy,   OS_IrqDummy, OS_IrqDummy, OS_IrqDummy,
};

extern void OS_InitIrqTable(void)
{
    OSi_IrqThreadQueue = 0;
}

extern void OS_SetIrqFunction(OSIrqMask intr_bit, OSIrqFunction function)
{
    for (int index = 0; index < OS_IRQ_TABLE_MAX; index++) {
        if (intr_bit & 1) {
            OSIrqCallbackInfo* details = 0;
            if (REG_OS_IE_D0_SHIFT <= index && index <= REG_OS_IE_D3_SHIFT)
                details = &OSi_IrqCallbackInfo[index - REG_OS_IE_D0_SHIFT];
            else if (REG_OS_IE_T0_SHIFT <= index && index <= REG_OS_IE_T3_SHIFT)
                details = &OSi_IrqCallbackInfo[index - REG_OS_IE_T0_SHIFT + OSi_IRQCALLBACK_NO_TIMER0];
            else
                OS_IRQTable[index] = function;

            if (details) {
                details->irq_handler = (void (*)(void*))function;
                details->arg = 0;
                details->enable = 1;
            }
        }
        intr_bit >>= 1;
    }
}

extern OSIrqFunction OS_GetIrqFunction(OSIrqMask intr_bit)
{
    int index = 0;
    OSIrqFunction* handler = &OS_IRQTable[0];
    for (; index < OS_IRQ_TABLE_MAX; index++) {
        if (intr_bit & 1) {
            if (REG_OS_IE_D0_SHIFT <= index && index <= REG_OS_IE_D3_SHIFT)
                return (OSIrqFunction)OSi_IrqCallbackInfo[index - REG_OS_IE_D0_SHIFT].irq_handler;
            if (REG_OS_IE_T0_SHIFT <= index && index <= REG_OS_IE_T3_SHIFT)
                return (OSIrqFunction)OSi_IrqCallbackInfo[index - REG_OS_IE_T0_SHIFT + OSi_IRQCALLBACK_NO_TIMER0]
                        .irq_handler;
            return *handler;
        }
        intr_bit >>= 1;
        handler++;
    }
    return 0;
}

extern void OSi_EnterDmaCallback(u32 dmaNo, void (*callback)(void*), void* arg)
{
    OSIrqMask imask = 1UL << (REG_OS_IE_D0_SHIFT + dmaNo);

    OSi_IrqCallbackInfo[dmaNo].irq_handler = callback;
    OSi_IrqCallbackInfo[dmaNo].arg = arg;
    OSi_IrqCallbackInfo[dmaNo].enable = OS_EnableIrqMask(imask) & imask;
}

extern void OSi_EnterTimerCallback(u32 timer_no, void (*callback)(void*), void* arg)
{
    OSIrqMask imask = 1UL << (REG_OS_IE_T0_SHIFT + timer_no);

    (OSi_IrqCallbackInfo + OSi_IRQCALLBACK_NO_TIMER0)[timer_no].irq_handler = callback;
    (OSi_IrqCallbackInfo + OSi_IRQCALLBACK_NO_TIMER0)[timer_no].arg = arg;

    OS_EnableIrqMask(imask);
    (OSi_IrqCallbackInfo + OSi_IRQCALLBACK_NO_TIMER0)[timer_no].enable = 1;
}

extern OSIrqMask OS_SetIrqMask(OSIrqMask bit_mask)
{
    u16 ime = REG_IME;
    REG_IME = 0;
    OSIrqMask old = REG_IE;
    REG_IE = bit_mask;
    (void)REG_IME;
    REG_IME = ime;
    return old;
}

extern OSIrqMask OS_EnableIrqMask(OSIrqMask bit_mask)
{
    u16 ime = REG_IME;
    REG_IME = 0;
    OSIrqMask old = REG_IE;
    REG_IE = old | bit_mask;
    (void)REG_IME;
    REG_IME = ime;
    return old;
}

extern OSIrqMask OS_DisableIrqMask(OSIrqMask bit_mask)
{
    u16 ime = REG_IME;
    REG_IME = 0;
    OSIrqMask old = REG_IE;
    REG_IE = old & ~bit_mask;
    (void)REG_IME;
    REG_IME = ime;
    return old;
}

extern OSIrqMask OS_ResetRequestIrqMask(OSIrqMask bit_mask)
{
    u16 ime = REG_IME;
    REG_IME = 0;
    OSIrqMask old = REG_IF;
    REG_IF = bit_mask;
    (void)REG_IME;
    REG_IME = ime;
    return old;
}
