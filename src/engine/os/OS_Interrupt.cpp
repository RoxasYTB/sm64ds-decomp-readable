#include "nitro/os/interrupt.h"
#include "nitro/os/thread.h"
#include "nitro/hw/registers.h"

extern "C" {
extern OSThreadQueue OSi_IrqThreadQueue;

OSIrqFunction OS_IRQTable[OS_IRQ_TABLE_MAX] = {
    OS_IrqDummy,   OS_IrqDummy, OS_IrqDummy, OSi_IrqTimer0, OSi_IrqTimer1, OSi_IrqTimer2,
    OSi_IrqTimer3, OS_IrqDummy, OSi_IrqDma0, OSi_IrqDma1,   OSi_IrqDma2,   OSi_IrqDma3,
    OS_IrqDummy,   OS_IrqDummy, OS_IrqDummy, OS_IrqDummy,   OS_IrqDummy,   OS_IrqDummy,
    OS_IrqDummy,   OS_IrqDummy, OS_IrqDummy, OS_IrqDummy,
};
}

extern "C" void OS_InitIrqTable(void) {
    OSi_IrqThreadQueue = 0;
}

extern "C" void OS_SetIrqFunction(OSIrqMask intrBit, OSIrqFunction function) {
    for (int i = 0; i < OS_IRQ_TABLE_MAX; i++) {
        if (intrBit & 1) {
            OSIrqCallbackInfo *info = 0;
            if (REG_OS_IE_D0_SHIFT <= i && i <= REG_OS_IE_D3_SHIFT)
                info = &OSi_IrqCallbackInfo[i - REG_OS_IE_D0_SHIFT];
            else if (REG_OS_IE_T0_SHIFT <= i && i <= REG_OS_IE_T3_SHIFT)
                info = &OSi_IrqCallbackInfo[i - REG_OS_IE_T0_SHIFT + OSi_IRQCALLBACK_NO_TIMER0];
            else
                OS_IRQTable[i] = function;

            if (info) {
                info->func = (void (*)(void *))function;
                info->arg = 0;
                info->enable = 1;
            }
        }
        intrBit >>= 1;
    }
}

extern "C" OSIrqFunction OS_GetIrqFunction(OSIrqMask intrBit) {
    int i = 0;
    OSIrqFunction *funcPtr = &OS_IRQTable[0];
    for (; i < OS_IRQ_TABLE_MAX; i++) {
        if (intrBit & 1) {
            if (REG_OS_IE_D0_SHIFT <= i && i <= REG_OS_IE_D3_SHIFT)
                return (OSIrqFunction)OSi_IrqCallbackInfo[i - REG_OS_IE_D0_SHIFT].func;
            if (REG_OS_IE_T0_SHIFT <= i && i <= REG_OS_IE_T3_SHIFT)
                return (OSIrqFunction)
                    OSi_IrqCallbackInfo[i - REG_OS_IE_T0_SHIFT + OSi_IRQCALLBACK_NO_TIMER0]
                        .func;
            return *funcPtr;
        }
        intrBit >>= 1;
        funcPtr++;
    }
    return 0;
}

extern "C" void OSi_EnterDmaCallback(u32 dmaNo, void (*callback)(void *), void *arg) {
    OSIrqMask imask = 1UL << (REG_OS_IE_D0_SHIFT + dmaNo);

    OSi_IrqCallbackInfo[dmaNo].func = callback;
    OSi_IrqCallbackInfo[dmaNo].arg = arg;
    OSi_IrqCallbackInfo[dmaNo].enable = OS_EnableIrqMask(imask) & imask;
}

extern "C" void OSi_EnterTimerCallback(u32 timerNo, void (*callback)(void *), void *arg) {
    OSIrqMask imask = 1UL << (REG_OS_IE_T0_SHIFT + timerNo);

    (OSi_IrqCallbackInfo + OSi_IRQCALLBACK_NO_TIMER0)[timerNo].func = callback;
    (OSi_IrqCallbackInfo + OSi_IRQCALLBACK_NO_TIMER0)[timerNo].arg = arg;

    OS_EnableIrqMask(imask);
    (OSi_IrqCallbackInfo + OSi_IRQCALLBACK_NO_TIMER0)[timerNo].enable = 1;
}

extern "C" OSIrqMask OS_SetIrqMask(OSIrqMask mask) {
    u16 ime = REG_IME;
    REG_IME = 0;
    OSIrqMask old = REG_IE;
    REG_IE = mask;
    (void)REG_IME;
    REG_IME = ime;
    return old;
}

extern "C" OSIrqMask OS_EnableIrqMask(OSIrqMask mask) {
    u16 ime = REG_IME;
    REG_IME = 0;
    OSIrqMask old = REG_IE;
    REG_IE = old | mask;
    (void)REG_IME;
    REG_IME = ime;
    return old;
}

extern "C" OSIrqMask OS_DisableIrqMask(OSIrqMask mask) {
    u16 ime = REG_IME;
    REG_IME = 0;
    OSIrqMask old = REG_IE;
    REG_IE = old & ~mask;
    (void)REG_IME;
    REG_IME = ime;
    return old;
}

extern "C" OSIrqMask OS_ResetRequestIrqMask(OSIrqMask mask) {
    u16 ime = REG_IME;
    REG_IME = 0;
    OSIrqMask old = REG_IF;
    REG_IF = mask;
    (void)REG_IME;
    REG_IME = ime;
    return old;
}
