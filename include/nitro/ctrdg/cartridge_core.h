#ifndef NITRO_CTRDG_COMMON_H
#define NITRO_CTRDG_COMMON_H

#include "base_types.h"
#include "nitro/hw/memory_map.h"
#include "nitro/hw/memory_map_shared.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct CTRDGHeader {
    u32 startAddress;
    u8 nintendoLogo[0x9c];
    char titleName[12];
    u32 gameCode;
    u16 makerCode;
    u8 isRomCode;
    u8 machineCode;
    u8 deviceType;
    u8 exLsiID[3];
    u8 reserved_A[4];
    u8 softVersion;
    u8 complement;
    u16 moduleID;
} CTRDGHeader;

typedef struct CTRDGModuleInfo {
    u16 moduleID;
    u8 exLsiID[3];
    u8 isAgbCartridge : 1;
    u8 detectPullOut : 1;
    u8 : 6;
    u16 makerCode;
    u32 gameCode;
} CTRDGModuleInfo;

#define CTRDG_IS_ROM_CODE 0x96

#define CTRDGi_GetModuleIDImageAddr() ((u16 *)(HW_CTRDG_ROM + 0x0001fffe))
#define CTRDGi_GetModuleInfoAddr()    ((CTRDGModuleInfo *)HW_CTRDG_MODULE_INFO_BUF)

typedef struct CTRDGWork {
    volatile u16 subpState;
    u16 lockID;
} CTRDGWork;

void CTRDGi_InitCommon(void);
int CTRDG_IsExisting(void);
void CTRDGi_ChangeLatestAccessCycle(int *);
void CTRDGi_RestoreAccessCycle(int *);
void CTRDGi_LockByProcessor(u16, int *);
void CTRDGi_UnlockByProcessor(u16, int *);
void CTRDGi_SendtoPxi(u32);

#ifdef __cplusplus
}
#endif

#endif
