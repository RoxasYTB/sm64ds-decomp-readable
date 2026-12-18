//cpp
#include "Memory.h"
#include "nitro/os/thread.h"

extern "C" {

extern unsigned char gAsyncJobRunning;
extern OSThread gAsyncJobThread;
extern void *gAsyncJobStack;

/* Whether the background job is done: 1 if none was started (gAsyncJobRunning
   clear) or its thread (gAsyncJobThread, AsyncJob_Start starts it) has ended,
   in which case its allocated stack is freed and the job slot cleared;
   0 while it runs. The boot, entry and download-play scenes poll it. */
int AsyncJob_IsDone(void)
{
    if (gAsyncJobRunning == 0) return 1;
    if (OS_IsThreadTerminated(&gAsyncJobThread) == 0)
        return 0;
    if (gAsyncJobStack != 0) {
        Memory::Deallocate(gAsyncJobStack);
        gAsyncJobStack = 0;
    }
    gAsyncJobRunning = 0;
    return 1;
}
}
