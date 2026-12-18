//cpp
/* IRQ VBlank setup and the two VBlank waits. InstallVBlankHandler arms the
 * handler; VBlankHandler counts frames and wakes the two thread queues;
 * WaitForVBlank and WaitForNextFrame are the threads' side, sleeping on them.
 *
 * - gVBlankThreadQueue is woken on every VBlank: WaitForVBlank sleeps on it.
 * - gFrameThreadQueue is woken every gFrameStep VBlanks while gWaitingForFrame
 *   is up: WaitForNextFrame, the main loop's frame wait, sleeps on it.
 *
 * Edges: the two queues are referenced by these four functions and nothing
 * else in arm9. func_0201a490 before the run calls a hook on another
 * object; InstallSceneOverlayHooks after it installs the scene's actor create hooks.
 *
 * leftovers:
 * - Deferred codegen emits .text backwards, so the file is written highest
 *   address first and comes out in ROM order. Do not reorder.
 * - The queues are OSThreadQueue halfwords (nitro/os/thread.h); a word type
 *   turns the setup stores into str.
 * - The globals keep their linker names. Nothing in this file recovers one.
 */

#include "types.h"
#include "nitro/os/interrupt.h"
#include "nitro/os/interrupt_check.h"
#include "nitro/os/thread.h"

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

// 0x0201a534 (0x98)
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

// 0x0201a4e4 (0x50)
void InstallVBlankHandler(void) {
    gVBlankThreadQueue = 0;
    gFrameThreadQueue = 0;
    OS_SetIrqFunction(OS_IE_V_BLANK, IRQ::VBlankHandler);
    gVBlankHandlerInstalled = 1;
}

// 0x0201a4d0 (0x14)
/* Sleep until the next VBlank. */
extern "C" void WaitForVBlank(void) {
    OS_SleepThread(&gVBlankThreadQueue);
}

// 0x0201a4bc (0x14)
/* The main loops' frame wait (RunMainLoop and RunLinkErrorLoop raise
 * gWaitingForFrame around it). */
extern "C" void WaitForNextFrame(void) {
    OS_SleepThread(&gFrameThreadQueue);
}
