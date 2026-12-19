#include "engine/heap/memory_api.h"
#include "nitro/os/os_threads.h"

extern "C" {
extern unsigned char g_async_job_running;
extern OSThread g_async_job_thread;
extern void* g_async_job_stack;

int async_job_is_done(void)
{
    if (g_async_job_running == 0)
        return 1;
    if (OS_IsThreadTerminated(&g_async_job_thread) == 0)
        return 0;
    if (g_async_job_stack != 0) {
        Memory::deallocate(g_async_job_stack);
        g_async_job_stack = 0;
    }
    g_async_job_running = 0;
    return 1;
}
}
