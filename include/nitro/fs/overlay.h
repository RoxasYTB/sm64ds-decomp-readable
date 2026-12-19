#ifndef NITRO_FS_OVERLAY_H
#define NITRO_FS_OVERLAY_H

#include "types.h"
#include "nitro/mi/exMemory.h"
#include "private/fs_views.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef u32 FSOverlayID;

typedef void (*FSOverlayInitFunc)(void);

typedef struct FSOverlayInfoHeader {
    u32 id;
    u8 *ram_address;
    u32 ram_size;
    u32 bss_size;
    FSOverlayInitFunc *sinit_init;
    FSOverlayInitFunc *sinit_init_end;
    u32 file_id;
    u32 compressed : 24;
    u32 flag : 8;
} FSOverlayInfoHeader;

typedef struct FSOverlayInfo {
    FSOverlayInfoHeader header;
    int target;
} FSOverlayInfo;

typedef char FSOverlayInfo_size_must_be_0x24[sizeof(FSOverlayInfo) == 0x24 ? 1 : -1];

static inline u32 FS_GetOverlayTotalSize(const FSOverlayInfo *p_ovi) {
    return (u32)(p_ovi->header.ram_size + p_ovi->header.bss_size);
}

static inline u32 FS_GetOverlayImageSize(const FSOverlayInfo *p_ovi) {
    return (u32)(p_ovi->header.ram_size);
}

static inline void *FS_GetOverlayAddress(const FSOverlayInfo *p_ovi) {
    return p_ovi->header.ram_address;
}

FSFileID FS_GetOverlayFileID(const FSOverlayInfo *p_ovi);
int FS_LoadOverlayInfo(FSOverlayInfo *p_ovi, MIProcessor target, FSOverlayID id);
void FS_ClearOverlayImage(FSOverlayInfo *p_ovi);
void FS_StartOverlay(FSOverlayInfo *p_ovi);
void FS_EndOverlay(FSOverlayInfo *p_ovi);
int FS_UnloadOverlayImage(FSOverlayInfo *p_ovi);
int FS_UnloadOverlay(MIProcessor target, FSOverlayID id);
void FS_AttachOverlayTable(MIProcessor target, const void *ptr, u32 len);

int myFS_LoadOverlayInfo(FSOverlayInfo *info, int target, int id);
void PoisonOverlayMemory(FSOverlayInfo *info);

int FS_LoadOverlay(MIProcessor, FSOverlayID);

#ifdef __cplusplus
}
#endif

#endif
