#include "base_types.h"
#include "engine/task/background_job.h"
#include "engine/heap/memory_api.h"
#include "nitro/os/os_threads.h"

#define ASYNC_JOB_STACK_WARN_OFFSET 0x400

extern "C" {
extern unsigned char g_async_job_running;
extern void *g_async_job_stack;
extern OSThread g_async_job_thread;

int async_job_start(AsyncJobCallback callback, int argument, int priority, void *stack_base,
                  int stackSize) {
    void *stack;
    u32 size;
    if (g_async_job_running != 0) {
        callback(argument);
        return 1;
    }
    g_async_job_running = 1;
    size = stackSize;
    stack = stack_base;
    if (stack_base == 0) {
        stack = Memory::allocate(size, -4);
        g_async_job_stack = stack;
    }
    OS_CreateThread(&g_async_job_thread, (void (*)(void *))callback, (void *)argument,
                    (u8 *)stack + size, size, priority);
    OS_SetThreadStackWarningOffset(&g_async_job_thread, ASYNC_JOB_STACK_WARN_OFFSET);
    OS_WakeupThreadDirect(&g_async_job_thread);
    return 0;
}
}
