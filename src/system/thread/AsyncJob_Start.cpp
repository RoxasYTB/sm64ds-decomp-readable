//cpp
#include "types.h"
#include "AsyncJob.h"
#include "Memory.h"
#include "nitro/os/thread.h"

#define ASYNC_JOB_STACK_WARN_OFFSET 0x400 /* the stack warning offset of the job thread */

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
        stack = Memory::Allocate(size, -4); // -4: the alignment passed to Memory::Allocate
        gAsyncJobStack = stack;
    }
    /* The job's int argument goes to the SDK as a pointer. */
    OS_CreateThread(&gAsyncJobThread, (void (*)(void *))callback, (void *)argument,
                    (u8 *)stack + size, size, priority);
    OS_SetThreadStackWarningOffset(&gAsyncJobThread, ASYNC_JOB_STACK_WARN_OFFSET);
    OS_WakeupThreadDirect(&gAsyncJobThread);
    return 0;
}
}
