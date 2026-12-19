#include "nitro/os/system.h"
#include "nitro/os/interrupt.h"
#include "nitro/pxi/fifo.h"
#include "nitro/card/card_pullOut.h"

#define CARD_PXI_PULLED_OUT 2

#define FALSE 0

namespace IRQ {
void GameCardIREQMCHandler(void);
}

extern "C" {
extern u8 CARDi_IsPulledOutFlag[];
extern CARDPulledOutCallback CARD_UserCallback;
}

extern "C" {
void CARD_InitPulledOutCallback(void) {
    OSIntrMode saved = OS_DisableInterrupts();
    OS_SetIrqFunction(OS_IE_CARD_IREQ, IRQ::GameCardIREQMCHandler);
    OS_EnableIrqMask(OS_IE_CARD_IREQ);
    OS_RestoreInterrupts(saved);
}

void CARD_SetPulledOutCallback(CARDPulledOutCallback callback) {
    CARD_UserCallback = callback;
}

void CARD_TerminateForPulledOut(void) {
    while (PXI_SendWordByFifo(PXI_FIFO_TAG_CTRDG, CARD_PXI_PULLED_OUT, FALSE) != PXI_FIFO_SUCCESS)
        ;
    for (;;)
        ;
}
}

namespace IRQ {
void GameCardIREQMCHandler() {
    CARDPulledOutCallback callback = CARD_UserCallback;
    int result = 1;
    *(int *)CARDi_IsPulledOutFlag = result;
    if (callback)
        result = callback();
    if (result == 0)
        return;
    CARD_TerminateForPulledOut();
}
}

u8 CARDi_IsPulledOutFlag[8];
