//cpp
#include "types.h"
#include "Link.h"
#include "nitro/os/system.h"
#include "nitro/fx/fx_trig.h"
#include "nitro/os/thread.h"
#include "nitro/spi/pm.h"
#include "nitro/pxi/fifo.h"

#define CARD_PXI_PULLED_OUT 2 /* the word sent to the ARM7 on a pulled-out card */

#define FALSE 0

extern "C" int Wireless_GetStatus(void);
extern "C" void Wireless_Shutdown(void);
extern "C" void WaitForVBlank(void);
extern unsigned char gIsSleeping;

void HaltForever(void) {
    for (;;) {
        OS_DisableInterrupts();
        OS_Halt();
    }
}

void SignalArm7AndHalt(void) {
    while (PXI_SendWordByFifo(PXI_FIFO_TAG_CTRDG, CARD_PXI_PULLED_OUT, FALSE) != PXI_FIFO_SUCCESS) {
    }
    HaltForever();
}

void CardPulledOutThread(void *arg) {
    int r;
    if (gIsSleeping != 0) {
        PM_ForceToPowerOff();
        SignalArm7AndHalt();
        return;
    }
    PMi_SendLEDPatternCommand(PM_LED_PATTERN_BLINK_HIGH);
    PMi_SetLED(PM_LED_ON);
    r = Wireless_GetStatus();
    if (r != WIRELESS_IDLE && r != WIRELESS_ERROR) {
        do {
            Wireless_Shutdown();
            WaitForVBlank();
            r = Wireless_GetStatus();
            if (r == WIRELESS_IDLE)
                break;
        } while (r != WIRELESS_ERROR);
    }
    PMi_SendLEDPatternCommand(PM_LED_PATTERN_ON);
    PMi_SetLED(PM_LED_ON);
    SignalArm7AndHalt();
}

/* The thread and its stack reuse the 0x4000-byte sin/cos table
   FX_SinCosTable_, which ends where FX_AtanTable_
   begins: the OSThread takes the table's top 0x94 bytes and its
   0x3f6c-byte stack runs down from there to the table's start. */
extern "C" int OnCardPulledOut(void) {
    OSThread *thread = (OSThread *)FX_AtanTable_ - 1;
    OS_CreateThread(thread, CardPulledOutThread, 0, thread, 0x3f6c, 0);
    OS_WakeupThreadDirect(thread);
    return 0;
}
