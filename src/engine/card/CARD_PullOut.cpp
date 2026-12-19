//cpp
/* Game-card pull-out detection (SDK card module), .text.
 * The card slot raises IE bit 20 (IREQ_MC) when the card is pulled. The
 * handler records the event, asks the game's callback whether to carry on,
 * and otherwise tells the ARM7 over PXI and stops.
 *
 * mwccarm emits .text in reverse source order, so the file reads from the
 * top of the run down: init, set callback, terminate, IRQ handler.
 *
 * The pulled-out flag and the callback word carry pret's card_pullOut.c
 * names, CARDi_IsPulledOutFlag and CARD_UserCallback.
 */
#include "nitro/os/system.h"
#include "nitro/os/interrupt.h"
#include "nitro/pxi/fifo.h"
#include "nitro/card/card_pullOut.h"

#define CARD_PXI_PULLED_OUT 2 /* the word sent to the ARM7 on CARD_TerminateForPulledOut */

#define FALSE 0

namespace IRQ {

void GameCardIREQMCHandler(void);

}

extern "C" {
extern u8 CARDi_IsPulledOutFlag[];         /* set once the card has been pulled */
extern CARDPulledOutCallback CARD_UserCallback; /* nonzero return: terminate */
}

extern "C" {

// Install the pull-out handler on the card interrupt.
void CARD_InitPulledOutCallback(void) {
    OSIntrMode saved = OS_DisableInterrupts();
    OS_SetIrqFunction(OS_IE_CARD_IREQ, IRQ::GameCardIREQMCHandler);
    OS_EnableIrqMask(OS_IE_CARD_IREQ);
    OS_RestoreInterrupts(saved);
}

// Register the game's pull-out callback.
void CARD_SetPulledOutCallback(CARDPulledOutCallback callback) {
    CARD_UserCallback = callback;
}

// Tell the ARM7 the card is gone, then stop for good.
void CARD_TerminateForPulledOut(void) {
    while (PXI_SendWordByFifo(PXI_FIFO_TAG_CTRDG, CARD_PXI_PULLED_OUT, FALSE) != PXI_FIFO_SUCCESS)
        ;
    for (;;)
        ;
}
}

namespace IRQ {

// The card interrupt: flag it, then terminate unless the callback says no.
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

/* The pulled-out flag and the game callback word after it. One object;
   CARD_UserCallback is an interior label. */
u8 CARDi_IsPulledOutFlag[8];
