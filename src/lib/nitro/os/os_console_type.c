#include "nitro/os/os_cpu_mode.h"
#include "nitro/hw/memory_map_shared.h"
#include "nitro/os/os_spin_locks.h"
#include "nitro/os/os_console_type.h"

int OSi_ConsoleTypeCache = (int)OSi_CONSOLE_NOT_DETECT;

int OSi_GetDeviceType(void);
int OSi_IsRunOnDebugger(void);

int OS_IsRunOnEmulator(void)
{
    return 0;
}

u32 OS_GetConsoleType(void)
{
    if (OSi_ConsoleTypeCache == (int)OSi_CONSOLE_NOT_DETECT) {
        int type = OSi_GetDeviceType();

        if (OS_IsRunOnEmulator())
            type |= OS_CONSOLE_ENSATA;
        else if (OSi_IsRunOnDebugger())
            type |= OS_CONSOLE_ISDEBUGGER;
        else if (type & OS_CONSOLE_DEV_CARTRIDGE)
            type |= OS_CONSOLE_ISEMULATOR;
        else
            type |= OS_CONSOLE_NITRO;

        OSi_ConsoleTypeCache = type | *(u16*)HW_MMEMCHECKER_SUB;
    }
    return OSi_ConsoleTypeCache;
}

int OSi_GetDeviceType(void)
{
    int result;
    int checked = 0;
    u16 lock_id;
    s32 ret;
    OSIntrMode enabled;

    lock_id = (u16)OS_GetLockID();
    result = checked;

    do {
        ret = -1;
        enabled = OS_DisableInterrupts();

        if ((OS_ReadOwnerOfLockCartridge() & OS_MAINP_LOCKED_FLAG) != 0
            || (ret = OS_TryLockCartridge(lock_id)) == 0) {
            if (((u32*)HW_CTRDG_ROM)[0] == 'TNIN' && ((u32*)HW_CTRDG_ROM)[1] == 'ODNE')
                result = OS_CONSOLE_DEV_CARTRIDGE;
            else
                result = OS_CONSOLE_DEV_CARD;

            if (ret == 0) {
                OS_UnlockCartridge(lock_id);
                checked = 1;
            }
        }

        OS_RestoreInterrupts(enabled);
    } while (checked == 0);

    return result;
}

int OSi_IsRunOnDebugger(void)
{
    u32 check_address;
    if (*(volatile u16*)HW_CHECK_DEBUGGER_SW == 0)
        check_address = HW_CHECK_DEBUGGER_BUF1;
    else
        check_address = HW_CHECK_DEBUGGER_BUF2;
    return *(volatile u16*)check_address == 1;
}
