#include "nitro/os/os_cpu_mode.h"
#include "nitro/hw/io_registers.h"
#include "nitro/os/os_spin_locks.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nitro/mi/mi_atomic_swap.h"

#define OS_LOCK_ID_INIT           0x7e
#define OS_LOCK_ID_KEPT           0x7f
#define OS_LOCK_ID_FLAGS_INIT_0  0xffffffff
#define OS_LOCK_ID_FLAGS_INIT_1  0xffff0000
#define OS_SHARED_LOCK_BUF_SIZE   0x28
#define OS_EXMEMCNT_CARD_ARM7     0x800
#define OS_EXMEMCNT_CART_ARM7     0x80
#define OS_UNLOCK_NOT_OWNER       (-2)
#define OS_SPIN_WAIT_CYCLES       0x1000

u32 sIsLockInitialized;

void OS_InitLock(void)
{
    OSLockWord* lockp;
    volatile u32 zero;

    if (sIsLockInitialized) {
        return;
    }
    sIsLockInitialized = 1;

    lockp = (OSLockWord*)HW_INIT_LOCK_BUF;
    lockp->lockFlag = 0;

    OS_TryLockByWord(OS_LOCK_ID_INIT, lockp, 0);

    while (lockp->extension) {
        OSi_WaitByLoop();
    }

    ((u32*)HW_LOCK_ID_FLAG_MAIN)[0] = OS_LOCK_ID_FLAGS_INIT_0;
    ((u32*)HW_LOCK_ID_FLAG_MAIN)[1] = OS_LOCK_ID_FLAGS_INIT_1;

    zero = 0;
    MI_CpuFill32((void*)HW_SHARED_LOCK_BUF, zero, OS_SHARED_LOCK_BUF_SIZE);

    REG_EXMEMCNT |= OS_EXMEMCNT_CARD_ARM7;
    REG_EXMEMCNT |= OS_EXMEMCNT_CART_ARM7;

    OS_UnlockByWord(OS_LOCK_ID_INIT, lockp, 0);
    OS_TryLockByWord(OS_LOCK_ID_KEPT, lockp, 0);
}

s32 OSi_DoLockByWord(u16 lockID, OSLockWord* lockp, void (*ctrl_funcp)(void), u32 disable_fiq)
{
    s32 last_lock_flag;

    while ((last_lock_flag = OSi_DoTryLockByWord(lockID, lockp, ctrl_funcp, disable_fiq)) > 0) {
        OSi_WaitByLoop();
    }

    return last_lock_flag;
}

s32 OS_TryLockByWord(u16 lockID, OSLockWord* lockp, void (*ctrl_funcp)(void))
{
    return OSi_DoLockByWord(lockID, lockp, ctrl_funcp, 0);
}

s32 OSi_DoUnlockByWord(u16 lockID, OSLockWord* lockp, void (*ctrl_funcp)(void), u32 disable_fiq)
{
    OSIntrMode last_intr_mode;

    if (lockID != lockp->ownerID) {
        return OS_UNLOCK_NOT_OWNER;
    }

    last_intr_mode = disable_fiq ? OS_DisableInterrupts_IrqAndFiq() : OS_DisableInterrupts();

    lockp->ownerID = 0;
    if (ctrl_funcp) {
        ctrl_funcp();
    }
    lockp->lockFlag = 0;

    if (disable_fiq) {
        OS_RestoreInterrupts_IrqAndFiq(last_intr_mode);
    } else {
        OS_RestoreInterrupts(last_intr_mode);
    }

    return 0;
}

s32 OS_UnlockByWord(u16 lockID, OSLockWord* lockp, void (*ctrl_funcp)(void))
{
    return OSi_DoUnlockByWord(lockID, lockp, ctrl_funcp, 0);
}

s32 OSi_DoTryLockByWord(u16 lockID, OSLockWord* lockp, void (*ctrl_funcp)(void), u32 disable_fiq)
{
    OSIntrMode last_intr_mode = disable_fiq ? OS_DisableInterrupts_IrqAndFiq() : OS_DisableInterrupts();

    s32 last_lock_flag = MI_SwapWord(lockID, &lockp->lockFlag);

    if (!last_lock_flag) {
        if (ctrl_funcp) {
            ctrl_funcp();
        }
        lockp->ownerID = lockID;
    }

    if (disable_fiq) {
        OS_RestoreInterrupts_IrqAndFiq(last_intr_mode);
    } else {
        OS_RestoreInterrupts(last_intr_mode);
    }

    return last_lock_flag;
}

s32 OS_UnlockCartridge(u16 lockID)
{
    return OSi_DoUnlockByWord(lockID, (OSLockWord*)HW_CTRDG_LOCK_BUF, OSi_FreeCartridgeBus, 1);
}

s32 OS_TryLockCartridge(u16 lockID)
{
    return OSi_DoTryLockByWord(lockID, (OSLockWord*)HW_CTRDG_LOCK_BUF, OSi_AllocateCartridgeBus, 1);
}

void OSi_AllocateCartridgeBus(void)
{
    REG_EXMEMCNT &= ~OS_EXMEMCNT_CART_ARM7;
}

void OSi_FreeCartridgeBus(void)
{
    REG_EXMEMCNT |= OS_EXMEMCNT_CART_ARM7;
}

s32 OS_TryLockCard(u16 lockID)
{
    return OS_TryLockByWord(lockID, (OSLockWord*)HW_CARD_LOCK_BUF, OSi_AllocateCardBus);
}

s32 OS_UnlockCard(u16 lockID)
{
    return OS_UnlockByWord(lockID, (OSLockWord*)HW_CARD_LOCK_BUF, OSi_FreeCardBus);
}

void OSi_AllocateCardBus(void)
{
    REG_EXMEMCNT &= ~OS_EXMEMCNT_CARD_ARM7;
}

void OSi_FreeCardBus(void)
{
    REG_EXMEMCNT |= OS_EXMEMCNT_CARD_ARM7;
}

u16 OS_ReadOwnerOfLockWord(OSLockWord* lock)
{
    return lock->ownerID;
}

void OSi_WaitByLoop(void)
{
    OS_SpinWait(OS_SPIN_WAIT_CYCLES);
}

asm s32 OS_UnLockCartridge(u16 lockID)
{
    ldr r1, =OS_UnlockCartridge
    bx r1
}

asm s32 OS_GetLockID(void)
{
    ldr r3, =HW_LOCK_ID_FLAG_MAIN
    ldr r1, [r3, #0]
    clz r2, r1
    cmp r2, #0x20
    movne r0, #0x40
    bne found
    add r3, r3, #4
    ldr r1, [r3, #0]
    clz r2, r1
    cmp r2, #0x20
    ldr r0, =0xfffffffd
    bxeq lr
    mov r0, #0x60
found:
    add r0, r0, r2
    mov r1, #0x80000000
    mov r1, r1, lsr r2
    ldr r2, [r3, #0]
    bic r2, r2, r1
    str r2, [r3, #0]
    bx lr
}

asm void OS_ReleaseLockID(u16 lockID)
{
    ldr r3, =HW_LOCK_ID_FLAG_MAIN
    cmp r0, #0x60
    addpl r3, r3, #4
    subpl r0, r0, #0x60
    submi r0, r0, #0x40
    mov r1, #0x80000000
    mov r1, r1, lsr r0
    ldr r2, [r3, #0]
    orr r2, r2, r1
    str r2, [r3, #0]
    bx lr
}
