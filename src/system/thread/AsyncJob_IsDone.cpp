#include "Memory.h"
#include "nitro/os/thread.h"

extern "C" {
extern unsigned char gAsyncJobRunning;
extern OSThread gAsyncJobThread;
extern void *gAsyncJobStack;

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
