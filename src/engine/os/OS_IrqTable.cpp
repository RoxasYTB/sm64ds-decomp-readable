#include "nitro/os/interrupt.h"
#include "nitro/os/interrupt_check.h"

extern "C" {
extern u16 OSi_IrqCallbackInfoIndex[OSi_IRQCALLBACK_NUM];

void OS_IrqDummy(void) {}

void OSi_IrqCallback(s32 index) {
    OSIrqMask imask = 1UL << OSi_IrqCallbackInfoIndex[index];
    void (*callback)(void *) = OSi_IrqCallbackInfo[index].func;

    OSi_IrqCallbackInfo[index].func = 0;

    if (callback) {
        callback(OSi_IrqCallbackInfo[index].arg);
    }

    OS_SetIrqCheckFlag(imask);

    if (!OSi_IrqCallbackInfo[index].enable) {
        OS_DisableIrqMask(imask);
    }
}

void OSi_IrqDma0(void) {
    OSi_IrqCallback(OSi_IRQCALLBACK_NO_DMA0);
}

void OSi_IrqDma1(void) {
    OSi_IrqCallback(OSi_IRQCALLBACK_NO_DMA1);
}

void OSi_IrqDma2(void) {
    OSi_IrqCallback(OSi_IRQCALLBACK_NO_DMA2);
}

void OSi_IrqDma3(void) {
    OSi_IrqCallback(OSi_IRQCALLBACK_NO_DMA3);
}

void OSi_IrqTimer0(void) {
    OSi_IrqCallback(OSi_IRQCALLBACK_NO_TIMER0);
}

void OSi_IrqTimer1(void) {
    OSi_IrqCallback(OSi_IRQCALLBACK_NO_TIMER1);
}

void OSi_IrqTimer2(void) {
    OSi_IrqCallback(OSi_IRQCALLBACK_NO_TIMER2);
}

void OSi_IrqTimer3(void) {
    OSi_IrqCallback(OSi_IRQCALLBACK_NO_TIMER3);
}
}
