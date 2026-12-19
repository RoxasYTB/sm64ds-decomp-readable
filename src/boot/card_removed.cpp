#include "base_types.h"
#include "engine/link/wireless_session.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/os/os_threads.h"
#include "nitro/spi/spi_power.h"
#include "nitro/pxi/pxi_fifo_queue.h"

#define CARD_PXI_PULLED_OUT 2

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

extern "C" int OnCardPulledOut(void) {
    OSThread *thread = (OSThread *)FX_AtanTable_ - 1;
    OS_CreateThread(thread, CardPulledOutThread, 0, thread, 0x3f6c, 0);
    OS_WakeupThreadDirect(thread);
    return 0;
}
