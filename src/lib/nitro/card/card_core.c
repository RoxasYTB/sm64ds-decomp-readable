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
        CARDiCommon* const p = &g_card_common;
        p->flag &= ~CARD_STAT_REQ;
        OS_WakeupThreadDirect(p->cur_th);
    }
}

void CARDi_TaskThread(void* arg)
{
    CARDiCommon* const p = &g_card_common;
    for (;;) {
        OSIntrMode bak_psr = OS_DisableInterrupts();
        for (;;) {
            if (p->flag & CARD_STAT_TASK)
                break;
            p->cur_th = &p->thread;
            OS_SleepThread(0);
        }
        OS_RestoreInterrupts(bak_psr);
        (*p->task_func)(p);
    }
}

void CARDi_SetTask(void (*task)(CARDiCommon*))
{
    CARDiCommon* const p = &g_card_common;
    u32 priority = p->priority;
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
    OS_SetThreadPriority(&p->thread, priority);
    p->cur_th = &p->thread;
    p->task_func = task;
    p->flag |= CARD_STAT_TASK;
    OS_WakeupThreadDirect(&p->thread);
}

void CARDi_LockResource(int owner, int target)
{
    CARDiCommon* const p = &g_card_common;
    OSIntrMode saved = OS_DisableInterrupts();
    if (p->lock_owner == owner) {
        if (p->lock_target != target)
            OS_Terminate();
    } else {
        while (p->lock_owner != OS_LOCK_ID_ERROR)
            OS_SleepThread(&p->lock_queue);
        p->lock_owner = owner;
        p->lock_target = target;
    }
    ++p->lock_ref;
    p->cmd->result = CARD_RESULT_SUCCESS;
    OS_RestoreInterrupts(saved);
}

void CARDi_UnlockResource(int owner, int target)
{
    CARDiCommon* p = &g_card_common;
    OSIntrMode saved = OS_DisableInterrupts();
    if (p->lock_owner != owner || !p->lock_ref) {
        OS_Terminate();
    } else {
        if (p->lock_target != target)
            OS_Terminate();
        if (!--p->lock_ref) {
            p->lock_owner = OS_LOCK_ID_ERROR;
            p->lock_target = CARD_TARGET_NONE;
            OS_WakeupThread(&p->lock_queue);
        }
    }
    p->cmd->result = CARD_RESULT_SUCCESS;
    OS_RestoreInterrupts(saved);
}

void CARDi_InitCommon(void)
{
    CARDiCommon* p = &g_card_common;
    p->lock_owner = OS_LOCK_ID_ERROR;
    p->lock_ref = 0;
    p->lock_target = CARD_TARGET_NONE;
    p->cmd = &s_card_arg;
    {
        volatile u32 fill = 0;
        MI_CpuFillFast(&s_card_arg, fill, sizeof(s_card_arg));
    }
    DC_FlushRange(&s_card_arg, sizeof(s_card_arg));
    p->lock_queue = 0;
    p->busy_q = 0;
    p->priority = CARD_THREAD_PRIORITY_DEFAULT;
    OS_CreateThread(&p->thread, CARDi_TaskThread, 0, &gCurrentBackupSpec, CARD_TASK_STACK_SIZE, p->priority);
    OS_WakeupThreadDirect(&p->thread);
    PXI_SetFifoRecvCallback(PXI_FIFO_TAG_FS, CARDi_OnFifoRecv);
}

int CARDi_WaitAsync(void)
{
    CARDiCommon* const p = &g_card_common;
    OSIntrMode saved = OS_DisableInterrupts();
    while (p->flag & CARD_STAT_BUSY)
        OS_SleepThread(&p->busy_q);
    OS_RestoreInterrupts(saved);
    return p->cmd->result == CARD_RESULT_SUCCESS;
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
