#include "base_types.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/card/card_core.h"
#include "nitro/os/os_spin_locks.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nitro/pxi/pxi_fifo_queue.h"

#define CARD_TASK_STACK_SIZE 0x400

#define CARD_THREAD_PRIORITY_LOWEST 31

#define OS_LOCK_ID_ERROR (-3)
#define CARD_TARGET_NONE 0
#define CARD_TARGET_ROM 1
#define CARD_TARGET_BACKUP 2
#define CARD_THREAD_PRIORITY_DEFAULT 4
#define CARD_THREAD_PRIORITY_HIGHER 0x20
#define CARD_THREAD_PRIORITY_LOWER 0x21

CARDiCommandArg s_card_arg;
CARDiCommon g_card_common;
u32 s_card_thread_stack[0x100];
struct CardBackupDesc;
extern struct CardBackupDesc* gCurrentBackupSpec;

typedef int BOOL;

void CARDi_OnFifoRecv(PXIFifoTag tag, u32 data, BOOL err)
{
    if ((tag == PXI_FIFO_TAG_FS) && err) {
        CARDiCommon* const cursor = &g_card_common;
        cursor->flag &= ~CARD_STAT_REQ;
        OS_WakeupThreadDirect(cursor->cur_th);
    }
}

void CARDi_TaskThread(void* arg)
{
    CARDiCommon* const cursor = &g_card_common;
    for (;;) {
        OSIntrMode saved_psr = OS_DisableInterrupts();
        for (;;) {
            if (cursor->flag & CARD_STAT_TASK)
                break;
            cursor->cur_th = &cursor->thread;
            OS_SleepThread(0);
        }
        OS_RestoreInterrupts(saved_psr);
        (*cursor->task_func)(cursor);
    }
}

void CARDi_SetTask(void (*task)(CARDiCommon*))
{
    CARDiCommon* const cursor = &g_card_common;
    u32 priority = cursor->priority;
    switch (priority) {
        case CARD_THREAD_PRIORITY_HIGHER:
            priority = OS_GetThreadPriority(OSi_ThreadInfo.current);
            if (priority != 0)
                priority -= 1;
            break;
        case CARD_THREAD_PRIORITY_LOWER:
            priority = OS_GetThreadPriority(OSi_ThreadInfo.current);
            if (priority < CARD_THREAD_PRIORITY_LOWEST)
                priority += 1;
            break;
    }
    OS_SetThreadPriority(&cursor->thread, priority);
    cursor->cur_th = &cursor->thread;
    cursor->task_func = task;
    cursor->flag |= CARD_STAT_TASK;
    OS_WakeupThreadDirect(&cursor->thread);
}

void CARDi_LockResource(int owner, int goal)
{
    CARDiCommon* const cursor = &g_card_common;
    OSIntrMode saved = OS_DisableInterrupts();
    if (cursor->lock_owner == owner) {
        if (cursor->lock_target != goal)
            OS_Terminate();
    } else {
        while (cursor->lock_owner != OS_LOCK_ID_ERROR)
            OS_SleepThread(&cursor->lock_queue);
        cursor->lock_owner = owner;
        cursor->lock_target = goal;
    }
    ++cursor->lock_ref;
    cursor->cmd->result = CARD_RESULT_SUCCESS;
    OS_RestoreInterrupts(saved);
}

void CARDi_UnlockResource(int owner, int goal)
{
    CARDiCommon* cursor = &g_card_common;
    OSIntrMode saved = OS_DisableInterrupts();
    if (cursor->lock_owner != owner || !cursor->lock_ref) {
        OS_Terminate();
    } else {
        if (cursor->lock_target != goal)
            OS_Terminate();
        if (!--cursor->lock_ref) {
            cursor->lock_owner = OS_LOCK_ID_ERROR;
            cursor->lock_target = CARD_TARGET_NONE;
            OS_WakeupThread(&cursor->lock_queue);
        }
    }
    cursor->cmd->result = CARD_RESULT_SUCCESS;
    OS_RestoreInterrupts(saved);
}

void CARDi_InitCommon(void)
{
    CARDiCommon* cursor = &g_card_common;
    cursor->lock_owner = OS_LOCK_ID_ERROR;
    cursor->lock_ref = 0;
    cursor->lock_target = CARD_TARGET_NONE;
    cursor->cmd = &s_card_arg;
    {
        volatile u32 fill = 0;
        MI_CpuFillFast(&s_card_arg, fill, sizeof(s_card_arg));
    }
    DC_FlushRange(&s_card_arg, sizeof(s_card_arg));
    cursor->lock_queue = 0;
    cursor->busy_q = 0;
    cursor->priority = CARD_THREAD_PRIORITY_DEFAULT;
    OS_CreateThread(&cursor->thread, CARDi_TaskThread, 0, &gCurrentBackupSpec, CARD_TASK_STACK_SIZE, cursor->priority);
    OS_WakeupThreadDirect(&cursor->thread);
    PXI_SetFifoRecvCallback(PXI_FIFO_TAG_FS, CARDi_OnFifoRecv);
}

int CARDi_WaitAsync(void)
{
    CARDiCommon* const cursor = &g_card_common;
    OSIntrMode saved = OS_DisableInterrupts();
    while (cursor->flag & CARD_STAT_BUSY)
        OS_SleepThread(&cursor->busy_q);
    OS_RestoreInterrupts(saved);
    return cursor->cmd->result == CARD_RESULT_SUCCESS;
}

void CARD_LockRom(u16 lockID)
{
    CARDi_LockResource(lockID, CARD_TARGET_ROM);
    OS_TryLockCard(lockID);
}

void CARD_UnlockRom(u16 lockID)
{
    OS_UnlockCard(lockID);
    CARDi_UnlockResource(lockID, CARD_TARGET_ROM);
}

void CARD_LockBackup(u16 lockID)
{
    CARDi_LockResource(lockID, CARD_TARGET_BACKUP);
}

void CARD_UnlockBackup(u16 lockID)
{
    CARDi_UnlockResource(lockID, CARD_TARGET_BACKUP);
}
