//cpp
#include "Heap.h"
#include "Memory.h"
#include "nitro/os/exception.h"
#include "nitro/os/thread.h"
#include "nitro/os/alarm.h"
#include "nitro/os/tick.h"

#define HEAP_NODE_ID_INIT 2 /* root heap node ID while InitGame runs */
#define HEAP_NODE_ID_MAIN 3 /* ...and while RunMainLoop runs */

extern "C" void OS_SetUserExceptionHandler(OSExceptionHandler handler, void *arg);
extern void InitGame(void);
extern void RunMainLoop(void);
extern "C" {

/* The game's exception handler: it takes the context and ignores arg, which
 * NitroMain passes as the launcher thread (the thread NitroMain runs on). */
extern void GameExceptionHandler(u32 context, void *arg);
}

void NitroMain(void) {
    OS_InitTick();
    OS_InitAlarm();
    OS_SetUserExceptionHandler(GameExceptionHandler, &OSi_LauncherThread);
    Memory::rootHeapPtr->SetNodeID(HEAP_NODE_ID_INIT);
    InitGame();
    Memory::rootHeapPtr->SetNodeID(HEAP_NODE_ID_MAIN);
    RunMainLoop();
}
