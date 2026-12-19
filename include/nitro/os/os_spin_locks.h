#ifndef NITRO_OS_SPINLOCK_H
#define NITRO_OS_SPINLOCK_H

#include "base_types.h"
#include "nitro/hw/memory_map_shared.h"

typedef volatile struct OSLockWord {
    u32 lockFlag;
    u16 ownerID;
    u16 extension;
} OSLockWord;

#define OS_MAINP_LOCKED_FLAG 0x40

#define OS_ReadOwnerOfLockCartridge() OS_ReadOwnerOfLockWord((OSLockWord *)HW_CTRDG_LOCK_BUF)

#ifdef __cplusplus
extern "C" {
#endif

void OS_InitLock(void);
s32 OSi_DoLockByWord(u16, OSLockWord *, void (*)(void), u32);
s32 OS_TryLockByWord(u16, OSLockWord *, void (*)(void));
s32 OSi_DoUnlockByWord(u16, OSLockWord *, void (*)(void), u32);
s32 OS_UnlockByWord(u16, OSLockWord *, void (*)(void));
s32 OSi_DoTryLockByWord(u16, OSLockWord *, void (*)(void), u32);
s32 OS_UnlockCartridge(u16);
s32 OS_UnLockCartridge(u16);
s32 OS_TryLockCartridge(u16);
void OSi_AllocateCartridgeBus(void);
void OSi_FreeCartridgeBus(void);
s32 OS_TryLockCard(u16);
s32 OS_UnlockCard(u16);
void OSi_AllocateCardBus(void);
void OSi_FreeCardBus(void);
u16 OS_ReadOwnerOfLockWord(OSLockWord *);
void OSi_WaitByLoop(void);
s32 OS_GetLockID(void);
void OS_ReleaseLockID(u16);

#ifdef __cplusplus
}
#endif

#endif
