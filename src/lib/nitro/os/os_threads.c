#include "base_types.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_threads.h"
#include "nitro/os/os_mutexes.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nitro/hw/memory_map_tcm.h"
#include "nitro/os/os_shared_work.h"

#define OS_STACK_CHECK_WORDS 2

typedef int BOOL;
#define TRUE 1
#define FALSE 0

#define OS_THREAD_LAUNCHER_PRIORITY 16
#define OS_THREAD_PRIORITY_MAX 31

#define OSi_STACK_CHECKNUM_BOTTOM 0xfddb597dUL
#define OSi_STACK_CHECKNUM_TOP 0x7bf9dd5bUL
#define OSi_STACK_CHECKNUM_WARN 0x597dfbd9UL

typedef char OSThreadSizeMustBe0x94[sizeof(OSThread) == 0x94 ? 1 : -1];
typedef char OSThreadInfoSizeMustBe0x54[sizeof(OSThreadInfo) == 0x54 ? 1 : -1];

extern void SDK_SYS_STACKSIZE(void);
extern void SDK_SECTION_ARENA_DTCM_START(void);
extern void SDK_IRQ_STACKSIZE(void);

OSSwitchThreadCallback OSi_SystemCallbackInSwitchThread;
BOOL OSi_IsThreadInitialized;
OSThread** OSi_CurrentThreadPtr;
OSThreadInfo OSi_ThreadInfo;
OSThread OSi_IdleThread;

#define OSi_IDLE_CHECKNUM_SIZE     (sizeof(u32) * 2 + HW_SVC_STACK_SIZE)
#define OSi_IDLE_SVC_SIZE          (sizeof(u32) * 32)
#define OSi_IDLE_THREAD_STACK_SIZE (OSi_IDLE_CHECKNUM_SIZE + OSi_IDLE_SVC_SIZE)

extern u32 OSi_IdleThreadStack[OSi_IDLE_THREAD_STACK_SIZE / sizeof(u32)];

OSSwitchThreadCallback OS_SetSwitchThreadCallback(OSSwitchThreadCallback handler);
void OSi_IdleThreadProc(void* unused);

s32 OSi_GetUnusedThreadId(void)
{
    int ix;
    for (ix = 0; ix < OS_THREAD_MAX_NUM; ix++) {
        if (OSi_ThreadInfo.entry[ix] == 0) {
            return ix;
        }
    }
    return -1;
}

void OSi_InsertThreadToList(OSThread* thread)
{
    OSThread* t = OSi_ThreadInfo.list;
    OSThread* prev_thread = 0;

    while (t != 0 && t->priority < thread->priority) {
        prev_thread = t;
        t = t->next;
    }

    if (prev_thread == 0) {
        thread->next = OSi_ThreadInfo.list;
        OSi_ThreadInfo.list = thread;
    } else {
        thread->next = prev_thread->next;
        prev_thread->next = thread;
    }
}

void OSi_RemoveThreadFromList(OSThread* thread)
{
    OSThread* t = OSi_ThreadInfo.list;
    OSThread* prev_thread = 0;

    while (t != 0 && t != thread) {
        prev_thread = t;
        t = t->next;
    }

    if (prev_thread == 0) {
        OSi_ThreadInfo.list = thread->next;
    } else {
        prev_thread->next = thread->next;
    }
}

void OS_InitThread(void)
{
    int ix;
    u32 stack_lo;
    u32 stack_hi;

    if (OSi_IsThreadInitialized) {
        return;
    }
    OSi_IsThreadInitialized = TRUE;

    for (ix = 0; ix < OS_THREAD_MAX_NUM; ix++) {
        OSi_ThreadInfo.entry[ix] = 0;
    }

    OSi_CurrentThreadPtr = &OSi_ThreadInfo.current;

    OSi_LauncherThread.priority = OS_THREAD_LAUNCHER_PRIORITY;
    OSi_LauncherThread.id = 0;
    OSi_LauncherThread.state = OS_THREAD_STATE_READY;
    OSi_LauncherThread.next = 0;
    OSi_LauncherThread.profiler = 0;

    OSi_ThreadInfo.entry[0] = &OSi_LauncherThread;
    OSi_ThreadInfo.list = &OSi_LauncherThread;
    OSi_ThreadInfo.current = &OSi_LauncherThread;

    if ((s32)SDK_SYS_STACKSIZE == 0) {
        stack_lo = (u32)SDK_SECTION_ARENA_DTCM_START - (s32)SDK_SYS_STACKSIZE;
    } else {
        stack_lo = HW_DTCM_SVC_STACK_END - (s32)SDK_IRQ_STACKSIZE - (s32)SDK_SYS_STACKSIZE;
    }
    stack_hi = HW_DTCM_SVC_STACK_END - (s32)SDK_IRQ_STACKSIZE;

    OSi_LauncherThread.stack_bottom = stack_hi;
    OSi_LauncherThread.stackTop = stack_lo;
    OSi_LauncherThread.stackWarningOffset = 0;
    *(u32*)(stack_hi - sizeof(u32)) = OSi_STACK_CHECKNUM_BOTTOM;
    *(u32*)OSi_LauncherThread.stackTop = OSi_STACK_CHECKNUM_TOP;
    OSi_LauncherThread.joinQueue = 0;

    OSi_ThreadInfo.max_entry = OS_THREAD_MAX_NUM;
    OSi_ThreadInfo.isNeedRescheduling = FALSE;
    OSi_ThreadInfo.irqDepth = 0;
    OS_GetSystemWork()->threadinfo_mainp = &OSi_ThreadInfo;

    OS_SetSwitchThreadCallback(0);

    OS_CreateThread(
            &OSi_IdleThread,
            OSi_IdleThreadProc,
            0,
            OSi_IdleThreadStack + OSi_IDLE_THREAD_STACK_SIZE / sizeof(u32),
            OSi_IDLE_THREAD_STACK_SIZE,
            OS_THREAD_PRIORITY_MAX
    );

    OSi_IdleThread.priority = OS_THREAD_PRIORITY_MAX + 1;
    OSi_IdleThread.state = OS_THREAD_STATE_READY;
}

void OS_CreateThread(OSThread* thread, void (*irq_handler)(void*), void* arg, void* stack, u32 stack_size, u32 prio)
{
    OSIntrMode saved_irq = OS_DisableInterrupts();
    s32 index = OSi_GetUnusedThreadId();
    if (index < 0) {
        OS_RestoreInterrupts(saved_irq);
        return;
    }

    thread->priority = prio;
    thread->id = index;
    thread->state = OS_THREAD_STATE_WAITING;
    thread->profiler = 0;
    OSi_ThreadInfo.entry[index] = thread;
    OSi_InsertThreadToList(thread);

    thread->stack_bottom = (u32)stack;
    thread->stackTop = (u32)stack - stack_size;
    thread->stackWarningOffset = 0;
    *(u32*)(thread->stack_bottom - sizeof(u32)) = OSi_STACK_CHECKNUM_BOTTOM;
    *(u32*)thread->stackTop = OSi_STACK_CHECKNUM_TOP;
    thread->joinQueue = 0;

    OS_InitContext(&thread->context, (u32)irq_handler, (u32)stack - sizeof(u32));
    thread->context.r[0] = (u32)arg;
    thread->context.lr = (u32)OS_ExitThread;

    {
        volatile int fill = 0;
        MI_CpuFill32(
                (void*)((u32)stack - stack_size + sizeof(u32)),
                fill,
                stack_size - OS_STACK_CHECK_WORDS * sizeof(u32)
        );
    }

    thread->mutex = 0;
    thread->mutexQueue.head = 0;
    thread->mutexQueue.tail = 0;
    OS_RestoreInterrupts(saved_irq);
}

void OS_ExitThread(void)
{
    OSThread* current_thread;

    OS_DisableInterrupts();
    current_thread = *OSi_CurrentThreadPtr;
    OSi_UnlockAllMutex(current_thread);
    OSi_RemoveThreadFromList(current_thread);
    OSi_ThreadInfo.entry[current_thread->id] = 0;
    current_thread->state = OS_THREAD_STATE_TERMINATED;
    OS_WakeupThread(&current_thread->joinQueue);
    OS_RescheduleThread();
}

void OS_JoinThread(OSThread* thread)
{
    OSIntrMode saved_irq = OS_DisableInterrupts();
    if (thread->state != OS_THREAD_STATE_TERMINATED) {
        OS_SleepThread(&thread->joinQueue);
    }
    OS_RestoreInterrupts(saved_irq);
}

BOOL OS_IsThreadTerminated(const OSThread* thread)
{
    return thread->state == OS_THREAD_STATE_TERMINATED;
}

void OS_SleepThread(OSThreadQueue* queue)
{
    OSIntrMode saved_irq = OS_DisableInterrupts();
    OSThread* current_thread = *OSi_CurrentThreadPtr;
    if (queue != 0) {
        *queue = *queue | (u16)(1 << current_thread->id);
    }
    current_thread->state = OS_THREAD_STATE_WAITING;
    OS_RescheduleThread();
    OS_RestoreInterrupts(saved_irq);
}

void OS_WakeupThread(OSThreadQueue* queue)
{
    OSIntrMode saved_irq = OS_DisableInterrupts();
    u32 bit_mask = *queue;
    if (bit_mask != 0) {
        OSThread* thread;
        for (thread = OSi_ThreadInfo.list; thread != 0; thread = thread->next) {
            if (bit_mask & (1 << thread->id)) {
                thread->state = OS_THREAD_STATE_READY;
            }
        }
        *queue = 0;
        OS_RescheduleThread();
    }
    OS_RestoreInterrupts(saved_irq);
}

void OS_WakeupThreadDirect(OSThread* thread)
{
    OSIntrMode saved_irq = OS_DisableInterrupts();
    thread->state = OS_THREAD_STATE_READY;
    OS_RescheduleThread();
    OS_RestoreInterrupts(saved_irq);
}

OSThread* OS_SelectThread(void)
{
    OSThread* thread = OSi_ThreadInfo.list;
    while (thread != 0 && thread->state != OS_THREAD_STATE_READY) {
        thread = thread->next;
    }
    return thread;
}

void OS_RescheduleThread(void)
{
    OSThread* current_thread;
    OSThread* next_thread;
    OSThreadInfo* info = &OSi_ThreadInfo;

    if (info->irqDepth != 0 || OS_GetProcMode() == OS_PROCMODE_IRQ) {
        info->isNeedRescheduling = TRUE;
        return;
    }

    current_thread = *OSi_CurrentThreadPtr;
    next_thread = OS_SelectThread();
    if (current_thread == next_thread || next_thread == 0) {
        return;
    }
    if (OS_SaveContext(&current_thread->context) != 0) {
        return;
    }
    if (OSi_SystemCallbackInSwitchThread != 0) {
        OSi_SystemCallbackInSwitchThread(current_thread, next_thread);
    }
    if (info->switchCallback != 0) {
        info->switchCallback(current_thread, next_thread);
    }
    OSi_ThreadInfo.current = next_thread;
    OS_LoadContext(&next_thread->context);
}

void OS_SetThreadStackWarningOffset(OSThread* thread, u32 offset)
{
    thread->stackWarningOffset = offset;
    *(u32*)(thread->stackTop + thread->stackWarningOffset) = OSi_STACK_CHECKNUM_WARN;
}

BOOL OS_SetThreadPriority(OSThread* thread, u32 prio)
{
    OSThread* t = OSi_ThreadInfo.list;
    OSThread* prev_thread = 0;
    OSIntrMode saved_irq = OS_DisableInterrupts();

    while (t != 0 && t != thread) {
        prev_thread = t;
        t = t->next;
    }

    if (t == 0 || t == &OSi_IdleThread) {
        OS_RestoreInterrupts(saved_irq);
        return FALSE;
    }

    if (t->priority != prio) {
        if (prev_thread == 0) {
            OSi_ThreadInfo.list = thread->next;
        } else {
            prev_thread->next = thread->next;
        }
        thread->priority = prio;
        OSi_InsertThreadToList(thread);
        OS_RescheduleThread();
    }

    OS_RestoreInterrupts(saved_irq);
    return TRUE;
}

u32 OS_GetThreadPriority(const OSThread* thread)
{
    return thread->priority;
}

OSSwitchThreadCallback OS_SetSwitchThreadCallback(OSSwitchThreadCallback handler)
{
    OSIntrMode saved_irq = OS_DisableInterrupts();
    OSSwitchThreadCallback prev = OSi_ThreadInfo.switchCallback;
    OSi_ThreadInfo.switchCallback = handler;
    OS_RestoreInterrupts(saved_irq);
    return prev;
}

void OSi_IdleThreadProc(void* unused)
{
#pragma unused(unused)
    OS_EnableInterrupts();
    for (;;) {
        OS_Halt();
    }
}
