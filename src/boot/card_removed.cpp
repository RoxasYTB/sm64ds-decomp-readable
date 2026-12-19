#include "base_types.h"
#include "engine/link/wireless_session.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/os/os_threads.h"
#include "nitro/spi/spi_power.h"
#include "nitro/pxi/pxi_fifo_queue.h"

#define CARD_PXI_PULLED_OUT 2

#define FALSE 0

extern "C" int wireless_get_status(void);
extern "C" void wireless_shutdown(void);
extern "C" void wait_for_v_blank(void);
extern unsigned char g_is_sleeping;

void halt_forever(void) {
    for (;;) {
        OS_DisableInterrupts();
        OS_Halt();
    }
}

void signal_arm7_and_halt(void) {
    while (PXI_SendWordByFifo(PXI_FIFO_TAG_CTRDG, CARD_PXI_PULLED_OUT, FALSE) != PXI_FIFO_SUCCESS) {
    }
    halt_forever();
}

void card_pulled_out_thread(void *arg) {
    int r;
    if (g_is_sleeping != 0) {
        PM_ForceToPowerOff();
        signal_arm7_and_halt();
        return;
    }
    PMi_SendLEDPatternCommand(PM_LED_PATTERN_BLINK_HIGH);
    PMi_SetLED(PM_LED_ON);
    r = wireless_get_status();
    if (r != WIRELESS_IDLE && r != WIRELESS_ERROR) {
        do {
            wireless_shutdown();
            wait_for_v_blank();
            r = wireless_get_status();
            if (r == WIRELESS_IDLE)
                break;
        } while (r != WIRELESS_ERROR);
    }
    PMi_SendLEDPatternCommand(PM_LED_PATTERN_ON);
    PMi_SetLED(PM_LED_ON);
    signal_arm7_and_halt();
}

extern "C" int on_card_pulled_out(void) {
    OSThread *thread = (OSThread *)FX_AtanTable_ - 1;
    OS_CreateThread(thread, card_pulled_out_thread, 0, thread, 0x3f6c, 0);
    OS_WakeupThreadDirect(thread);
    return 0;
}
