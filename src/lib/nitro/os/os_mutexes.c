#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_mutexes.h"

void OSi_EnqueueTail(OSThread* thread, OSMutex* mutex);
void OSi_DequeueItem(OSThread* thread, OSMutex* mutex);
OSMutex* OSi_DequeueHead(OSThread* thread);

void OS_InitMutex(OSMutex* mutex)
{
    mutex->queue = 0;
    mutex->thread = 0;
    mutex->count = 0;
}

void OS_LockMutex(OSMutex* mutex)
{
    OSIntrMode prev_intr = OS_DisableInterrupts();
    OSThread* current = OSi_ThreadInfo.current;

    for (;;) {
        if (mutex->thread == 0) {
            mutex->thread = current;
            mutex->count++;
            OSi_EnqueueTail(current, mutex);
            break;
        }
        if (mutex->thread == current) {
            mutex->count++;
            break;
        }
        current->mutex = mutex;
        OS_SleepThread(&mutex->queue);
        current->mutex = 0;
    }

    OS_RestoreInterrupts(prev_intr);
}

void OS_UnlockMutex(OSMutex* mutex)
{
    OSIntrMode prev_intr = OS_DisableInterrupts();
    OSThread* current = OSi_ThreadInfo.current;
    if (mutex->thread == current) {
        if (--mutex->count == 0) {
            OSi_DequeueItem(current, mutex);
            mutex->thread = 0;
            OS_WakeupThread(&mutex->queue);
        }
    }
    OS_RestoreInterrupts(prev_intr);
}

void OSi_UnlockAllMutex(OSThread* thread)
{
    OSMutex* mutex;
    while (thread->mutexQueue.head != 0) {
        mutex = OSi_DequeueHead(thread);
        mutex->count = 0;
        mutex->thread = 0;
        OS_WakeupThread(&mutex->queue);
    }
}

int OS_TryLockMutex(OSMutex* mutex)
{
    OSIntrMode prev_intr = OS_DisableInterrupts();
    OSThread* current = OSi_ThreadInfo.current;
    int was_locked;
    if (mutex->thread == 0) {
        mutex->thread = current;
        mutex->count++;
        was_locked = 1;
    } else if (mutex->thread == current) {
        mutex->count++;
        was_locked = 1;
    } else {
        was_locked = 0;
    }
    OS_RestoreInterrupts(prev_intr);
    return was_locked;
}

void OSi_EnqueueTail(OSThread* thread, OSMutex* mutex)
{
    OSMutex* prev = thread->mutexQueue.tail;
    if (prev == 0)
        thread->mutexQueue.head = mutex;
    else
        thread->mutexQueue.head->link.next = mutex;
    mutex->link.prev = prev;
    mutex->link.next = 0;
    thread->mutexQueue.tail = mutex;
}

void OSi_DequeueItem(OSThread* thread, OSMutex* mutex)
{
    OSMutex* next = mutex->link.next;
    OSMutex* prev = mutex->link.prev;
    if (next == 0)
        thread->mutexQueue.tail = prev;
    else
        next->link.prev = prev;
    if (prev == 0)
        thread->mutexQueue.head = next;
    else
        prev->link.next = next;
}

OSMutex* OSi_DequeueHead(OSThread* thread)
{
    OSMutex* mutex = thread->mutexQueue.head;
    OSMutex* next = mutex->link.next;
    if (next == 0)
        thread->mutexQueue.tail = 0;
    else
        next->link.prev = 0;
    thread->mutexQueue.head = next;
    return mutex;
}
