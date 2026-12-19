#include "base_types.h"
#include "nitro/os/os_interrupts.h"
#include "nitro/os/os_irq_check.h"
#include "nitro/os/os_threads.h"

extern "C" {
extern int gVBlanksThisFrame;
extern int gFrameStep;
extern u8 gWaitingForFrame;
extern u16 gFrameThreadQueue;
extern u16 gVBlankThreadQueue;
extern void RunGraphCallback3(void);
extern u8 gVBlankHandlerInstalled;
}
extern void CommitDisplayState(void);

namespace IRQ {
void VBlankHandler(void) {
    u16 *waiter;
    gVBlanksThisFrame = gVBlanksThisFrame + 1;
    if ((gVBlanksThisFrame >= gFrameStep) && (gWaitingForFrame != 0)) {
        OS_WakeupThread(&gFrameThreadQueue);
        gVBlanksThisFrame = 0;
        CommitDisplayState();
    }
    waiter = &gVBlankThreadQueue;
    OS_WakeupThread(waiter);
    OS_SetIrqCheckFlag(OS_IE_V_BLANK);
    RunGraphCallback3();
}
}

void InstallVBlankHandler(void) {
    gVBlankThreadQueue = 0;
    gFrameThreadQueue = 0;
    OS_SetIrqFunction(OS_IE_V_BLANK, IRQ::VBlankHandler);
    gVBlankHandlerInstalled = 1;
}

extern "C" void WaitForVBlank(void) {
    OS_SleepThread(&gVBlankThreadQueue);
}

extern "C" void WaitForNextFrame(void) {
    OS_SleepThread(&gFrameThreadQueue);
}
