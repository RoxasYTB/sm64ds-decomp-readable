#ifndef NITRO_OS_THREAD_H
#define NITRO_OS_THREAD_H

#include "base_types.h"
#include "nitro/os/os_cpu_context.h"

#ifdef __cplusplus
extern "C" {
#endif

#define OS_THREAD_MAX_NUM 16

typedef u16 OSThreadQueue;

#define OS_THREAD_STATE_WAITING 0
#define OS_THREAD_STATE_READY 1
#define OS_THREAD_STATE_TERMINATED 2

struct OSMutex;

typedef struct OSMutexQueue {
    struct OSMutex *head;
    struct OSMutex *tail;
} OSMutexQueue;

typedef struct OSThread {
    OSContext context;
    s32 state;
    struct OSThread *next;
    u32 id;
    u32 priority;
    void *profiler;
    struct OSMutex *mutex;
    OSMutexQueue mutexQueue;
    u32 stackTop;
    u32 stackBottom;
    u32 stackWarningOffset;
    u16 joinQueue;
} OSThread;

typedef struct OSMutexLink {
    struct OSMutex *prev;
    struct OSMutex *next;
} OSMutexLink;

typedef struct OSMutex {
    u16 queue;
    OSThread *thread;
    s32 count;
    OSMutexLink link;
} OSMutex;

typedef void (*OSSwitchThreadCallback)(OSThread *, OSThread *);

typedef struct OSThreadInfo {
    u16 isNeedRescheduling;
    u16 max_entry;
    u16 irqDepth;
    u16 padding;
    OSThread *current;
    OSThread *list;
    OSSwitchThreadCallback switchCallback;
    OSThread *entry[OS_THREAD_MAX_NUM];
} OSThreadInfo;

#define OS_THREADINFO_OFFSET_ISNEEDRESCHEDULING 0
#define OS_THREADINFO_OFFSET_MAX_ENTRY 2
#define OS_THREADINFO_OFFSET_IRQDEPTH 4
#define OS_THREADINFO_OFFSET_PADDING 6
#define OS_THREADINFO_OFFSET_CURRENT 8
#define OS_THREADINFO_OFFSET_LIST 12
#define OS_THREADINFO_OFFSET_SWITCHCALLBACK 16
#define OS_THREADINFO_OFFSET_ENTRY 20

#define OS_THREAD_OFFSET_CONTEXT 0
#define OS_THREAD_OFFSET_STATE (sizeof(OSContext))
#define OS_THREAD_OFFSET_NEXT (sizeof(OSContext) + sizeof(s32))
#define OS_THREAD_OFFSET_ID (OS_THREAD_OFFSET_NEXT + sizeof(OSThread *))

extern OSThreadInfo OSi_ThreadInfo;
extern OSThread OSi_LauncherThread;

void OS_InitThread(void);
void OS_CreateThread(OSThread *, void (*)(void *), void *, void *, u32, u32);
void OS_ExitThread(void);
void OS_JoinThread(OSThread *);
int OS_IsThreadTerminated(const OSThread *);
void OS_SleepThread(OSThreadQueue *);
void OS_WakeupThread(OSThreadQueue *);
void OS_WakeupThreadDirect(OSThread *);
OSThread *OS_SelectThread(void);
void OS_RescheduleThread(void);
void OS_SetThreadStackWarningOffset(OSThread *, u32);
int OS_SetThreadPriority(OSThread *, u32);
u32 OS_GetThreadPriority(const OSThread *);

#ifdef __cplusplus
}
#endif

#endif
