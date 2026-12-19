#include "base_types.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/os/os_spin_locks.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_system_reset.h"
#include "nitro/hw/io_registers.h"
#include "nitro/hw/memory_map_shared.h"
#include "nitro/mb/mb_api.h"

#define OS_PXI_RESET_REQUEST 0x10
#define ROMHDR_ARM9_ROM_OFFSET 0x20
#define ROMHDR_ARM9_RAM_ADDR   0x28
#define ROMHDR_ARM9_SIZE       0x2c
#define ROMHDR_ARM7_ROM_OFFSET 0x30
#define ROMHDR_ARM7_RAM_ADDR   0x38
#define ROMHDR_ARM7_SIZE       0x3c
#define ROM_ARM9_READ_START    0x8000

extern void OSi_SendToPxi(u16 data);
extern void OSi_ReloadRomData(void);
extern void OSi_DoBoot(void);
extern vu16 OSi_IsResetOccurred;
extern void OSReadROMArea(u32 src, void *dst, int len);

void OS_ResetSystem(u32 resetArg) {
    if (MB_IsMultiBootChild())
        OS_Terminate();

    *(u32 *)HW_RESET_PARAMETER_BUF = resetArg;
    OSi_SendToPxi(OS_PXI_RESET_REQUEST);

    while (OSi_IsResetOccurred == 0)
        ;

    REG_IME = 0;
    OSi_ReloadRomData();
    OSi_DoBoot();
}

void OSi_ReloadRomData(void) {
    u32 p = (u32)HW_ROM_HEADER_BUF;
    u32 src_arm9 = *(u32 *)(p + ROMHDR_ARM9_ROM_OFFSET);
    u32 dst_arm9 = *(u32 *)(p + ROMHDR_ARM9_RAM_ADDR);
    u32 len_arm9 = *(u32 *)(p + ROMHDR_ARM9_SIZE);

    OS_TryLockCard((u16)OS_GetLockID());
    DC_FlushAll();

    if (src_arm9 < ROM_ARM9_READ_START) {
        u32 diff = ROM_ARM9_READ_START - src_arm9;
        src_arm9 = ROM_ARM9_READ_START;
        dst_arm9 += diff;
        len_arm9 -= diff;
    }

    OSReadROMArea(src_arm9, (void *)dst_arm9, (int)len_arm9);

    {
        u32 src_arm7 = *(u32 *)(p + ROMHDR_ARM7_ROM_OFFSET);
        u32 dst_arm7 = *(u32 *)(p + ROMHDR_ARM7_RAM_ADDR);
        u32 len_arm7 = *(u32 *)(p + ROMHDR_ARM7_SIZE);

        OSReadROMArea(src_arm7, (void *)dst_arm7, (int)len_arm7);
    }
}
