//cpp
#include "types.h"
#include "AsyncJob.h"
#include "Memory.h"
#include "nitro/os/thread.h"

extern "C" {

extern unsigned char gAsyncJobRunning;
extern void *gAsyncJobStack;
extern OSThread gAsyncJobThread;

int AsyncJob_Start(AsyncJobCallback callback, int argument, int priority, void *stackBase,
                  int stackSize) {
    void *stack;
    u32 size;
    if (gAsyncJobRunning != 0) {
        callback(argument);
        return 1;
    }
    gAsyncJobRunning = 1;
    size = stackSize;
    stack = stackBase;
    if (stackBase == 0) {
        stack = Memory::Allocate(size, -4);
        gAsyncJobStack = stack;
    }
    /* The job's int argument goes to the SDK as a pointer. */
    OS_CreateThread(&gAsyncJobThread, (void (*)(void *))callback, (void *)argument,
                    (u8 *)stack + size, size, priority);
    OS_SetThreadStackWarningOffset(&gAsyncJobThread, 0x400);
    OS_WakeupThreadDirect(&gAsyncJobThread);
    return 0;
}
}
