#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_interrupts.h"
#include "nitro/pxi/pxi_fifo_queue.h"
#include "nitro/card/card_removal.h"

#define CARD_PXI_PULLED_OUT 2

#define FALSE 0

namespace InterruptState {
void on_card_ireq_mc(void);
}

extern "C" {
extern u8 CARDi_IsPulledOutFlag[];
extern CARDPulledOutCallback CARD_UserCallback;
}

extern "C" {
void CARD_InitPulledOutCallback(void)
{
    OSIntrMode saved = OS_DisableInterrupts();
    OS_SetIrqFunction(OS_IE_CARD_IREQ, InterruptState::on_card_ireq_mc);
    OS_EnableIrqMask(OS_IE_CARD_IREQ);
    OS_RestoreInterrupts(saved);
}

void CARD_SetPulledOutCallback(CARDPulledOutCallback callback)
{
    CARD_UserCallback = callback;
}

void CARD_TerminateForPulledOut(void)
{
    while (PXI_SendWordByFifo(PXI_FIFO_TAG_CTRDG, CARD_PXI_PULLED_OUT, FALSE) != PXI_FIFO_SUCCESS)
        ;
    for (;;)
        ;
}
}

namespace InterruptState {
void on_card_ireq_mc()
{
    CARDPulledOutCallback callback = CARD_UserCallback;
    int result = 1;
    *(int*)CARDi_IsPulledOutFlag = result;
    if (callback)
        result = callback();
    if (result == 0)
        return;
    CARD_TerminateForPulledOut();
}
}

u8 CARDi_IsPulledOutFlag[8];
