#include "nitro/os/os_interrupts.h"
#include "nitro/os/os_irq_check.h"

extern u16 OSi_IrqCallbackInfoIndex[OSi_IRQCALLBACK_NUM];

void OS_IrqDummy(void)
{ }

void OSi_IrqCallback(s32 index)
{
    OSIrqMask irq_mask = 1UL << OSi_IrqCallbackInfoIndex[index];
    void (*callback)(void*) = OSi_IrqCallbackInfo[index].irq_handler;

    OSi_IrqCallbackInfo[index].irq_handler = 0;

    if (callback) {
        callback(OSi_IrqCallbackInfo[index].arg);
    }

    OS_SetIrqCheckFlag(irq_mask);

    if (!OSi_IrqCallbackInfo[index].enable) {
        OS_DisableIrqMask(irq_mask);
    }
}

void OSi_IrqDma0(void)
{
    OSi_IrqCallback(OSi_IRQCALLBACK_NO_DMA0);
}

void OSi_IrqDma1(void)
{
    OSi_IrqCallback(OSi_IRQCALLBACK_NO_DMA1);
}

void OSi_IrqDma2(void)
{
    OSi_IrqCallback(OSi_IRQCALLBACK_NO_DMA2);
}

void OSi_IrqDma3(void)
{
    OSi_IrqCallback(OSi_IRQCALLBACK_NO_DMA3);
}

void OSi_IrqTimer0(void)
{
    OSi_IrqCallback(OSi_IRQCALLBACK_NO_TIMER0);
}

void OSi_IrqTimer1(void)
{
    OSi_IrqCallback(OSi_IRQCALLBACK_NO_TIMER1);
}

void OSi_IrqTimer2(void)
{
    OSi_IrqCallback(OSi_IRQCALLBACK_NO_TIMER2);
}

void OSi_IrqTimer3(void)
{
    OSi_IrqCallback(OSi_IRQCALLBACK_NO_TIMER3);
}
