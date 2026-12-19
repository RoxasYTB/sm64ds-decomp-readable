#include "base_types.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/card/card_rom_read.h"
#include "nitro/fs/fs_overlays.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nitro/fs/fs_file_handle.h"
#include "nitro/mb/mb_api.h"
#include "nitro/fs/fs_rom_archive.h"
#include "nitro/isd/isd_debugger.h"

#define FS_DIGEST_KEY_SIZE 64
typedef int BOOL;
#define TRUE  1
#define FALSE 0
#define NULL  ((void *)0)

typedef struct MWiDestructorChain {
    struct MWiDestructorChain* next;
    void (*dtor)(void*);
    void* obj;
} MWiDestructorChain;

#define FS_OVERLAY_FLAG_COMP   0x0001
#define FS_OVERLAY_FLAG_AUTH   0x0002
#define FS_OVERLAY_DIGEST_SIZE 20

const u8 s_fs_default_digest_key[0x40] = {
    0x21, 0x06, 0xc0, 0xde, 0xba, 0x98, 0xce, 0x3f, 0xa6, 0x92, 0xe3, 0x9d, 0x46, 0xf2, 0xed, 0x01,
    0x76, 0xe3, 0xcc, 0x08, 0x56, 0x23, 0x63, 0xfa, 0xca, 0xd4, 0xec, 0xdf, 0x9a, 0x62, 0x78, 0x34,
    0x8f, 0x6d, 0x63, 0x3c, 0xfe, 0x22, 0xca, 0x92, 0x20, 0x88, 0x97, 0x23, 0xd2, 0xcf, 0xae, 0xc2,
    0x32, 0x67, 0x8d, 0xfe, 0xca, 0x83, 0x64, 0x98, 0xac, 0xfd, 0x3e, 0x37, 0x87, 0x46, 0x58, 0x24,
};
const void* s_fs_digest_key_ptr = s_fs_default_digest_key;
int s_fs_digest_key_len = 0x40;

extern u8 SDK_OVERLAYTABLE_DIGEST[];
extern u8 SDK_OVERLAY_DIGEST[];
extern u8 SDK_OVERLAY_DIGEST_END[];
extern MWiDestructorChain* __global_destructor_chain;

void DGT_Hash2CalcHmac(u8* out, u8* msg, int msglen, u8* key, int keylen);
void MIi_UncompressBackward(void* bottom);
int DGT_SetOverlayTableMode(int flag);

void FS_ClearOverlayImage(FSOverlayInfo* ovi_ptr)
{
    u8* const addr = FS_GetOverlayAddress(ovi_ptr);
    const u32 image_size = FS_GetOverlayImageSize(ovi_ptr);
    const u32 total_size = FS_GetOverlayTotalSize(ovi_ptr);
    IC_InvalidateRange(addr, total_size);
    DC_InvalidateRange(addr, total_size);
    MI_CpuFill8(addr + image_size, 0, total_size - image_size);
}

FSFileID FS_GetOverlayFileID(const FSOverlayInfo* ovi_ptr)
{
    FSFileID result;
    result.arc = &g_fs_rom_archive;
    result.file_id = ovi_ptr->header.file_id;
    return result;
}

BOOL FSi_LoadOverlayInfoCore(
        FSOverlayInfo* ovi_ptr,
        MIProcessor target,
        FSOverlayID id,
        FSArchive* arc_ptr,
        u32 offset_arm9,
        u32 len_arm9,
        u32 offset_arm7,
        u32 len_arm7
)
{
    CARDRomRegion overlay_rec[1];
    u32 position;

    if (target == MI_PROCESSOR_ARM9) {
        overlay_rec->offset = offset_arm9;
        overlay_rec->length = len_arm9;
    } else {
        overlay_rec->offset = offset_arm7;
        overlay_rec->length = len_arm7;
    }

    position = (u32)id * sizeof(FSOverlayInfoHeader);

    if (position >= overlay_rec->length) {
        return FALSE;
    } else {
        FSFile file_ptr[1];
        FS_InitFile(file_ptr);
        FS_OpenFileDirect(file_ptr, arc_ptr, overlay_rec->offset + position, overlay_rec->offset + overlay_rec->length, (u32)~0);
        FS_ReadFile(file_ptr, ovi_ptr, sizeof(FSOverlayInfoHeader));
        FS_CloseFile(file_ptr);
        ovi_ptr->target = target;
    }

    return TRUE;
}

BOOL FS_LoadOverlayInfo(FSOverlayInfo* ovi_ptr, MIProcessor target, FSOverlayID id)
{
    CARDRomRegion* const overlay_rec = (target == MI_PROCESSOR_ARM9) ? &g_fs_overlay_table9 : &g_fs_overlay_table7;

    if (overlay_rec->offset) {
        const u32 position = (u32)id * sizeof(FSOverlayInfoHeader);

        if (position >= overlay_rec->length) {
            return FALSE;
        } else {
            MI_CpuCopy8((const void*)(overlay_rec->offset + position), ovi_ptr, sizeof(FSOverlayInfoHeader));
            ovi_ptr->target = target;
            return TRUE;
        }
    } else {
        const CARDRomRegion* const p_ovt9 = CARD_GetRomRegionOVT(MI_PROCESSOR_ARM9);
        const CARDRomRegion* const p_ovt7 = CARD_GetRomRegionOVT(MI_PROCESSOR_ARM7);
        return FSi_LoadOverlayInfoCore(
                ovi_ptr,
                target,
                id,
                &g_fs_rom_archive,
                p_ovt9->offset,
                p_ovt9->length,
                p_ovt7->offset,
                p_ovt7->length
        );
    }
}

int FSi_CompareDigest(const u8* spec_digest, void* src, int len_value)
{
    int i;
    u8 digest[FS_OVERLAY_DIGEST_SIZE];
    u8 digest_key[FS_DIGEST_KEY_SIZE];

    MI_CpuFill8(digest, 0, sizeof(digest));
    MI_CpuCopy8(s_fs_digest_key_ptr, digest_key, (u32)s_fs_digest_key_len);
    DGT_Hash2CalcHmac(digest, src, len_value, digest_key, s_fs_digest_key_len);

    for (i = 0; i < sizeof(digest); i += sizeof(u32)) {
        if (*(const u32*)(digest + i) != *(const u32*)(spec_digest + i))
            break;
    }

    return (i == sizeof(digest));
}

void FS_StartOverlay(FSOverlayInfo* ovi_ptr)
{
    const u32 flag = ovi_ptr->header.flag;
    u32 rare_size = (flag & FS_OVERLAY_FLAG_COMP) ? ovi_ptr->header.compressed : ovi_ptr->header.ram_size;

    if (MB_IsMultiBootChild()) {
        BOOL result = FALSE;

        if ((flag & FS_OVERLAY_FLAG_AUTH) != 0) {
            const u32 odt_max = (u32)((SDK_OVERLAY_DIGEST_END - SDK_OVERLAY_DIGEST) / FS_OVERLAY_DIGEST_SIZE);
            if (ovi_ptr->header.id < odt_max) {
                const u8* spec_digest = (SDK_OVERLAY_DIGEST + FS_OVERLAY_DIGEST_SIZE * ovi_ptr->header.id);
                result = FSi_CompareDigest(spec_digest, ovi_ptr->header.ram_address, (int)rare_size);
            }
        }
        if (!result) {
            MI_CpuClear8(ovi_ptr->header.ram_address, rare_size);
            OS_Terminate();
            return;
        }
    }

    if ((ovi_ptr->header.flag & FS_OVERLAY_FLAG_COMP) != 0) {
        MIi_UncompressBackward(ovi_ptr->header.ram_address + rare_size);
    }

    {
        FSOverlayInitFunc* cursor = ovi_ptr->header.sinit_init;
        FSOverlayInitFunc* q = ovi_ptr->header.sinit_init_end;

        for (; cursor < q; ++cursor) {
            if (*cursor)
                (**cursor)();
        }
    }
}

void FS_EndOverlay(FSOverlayInfo* ovi_ptr)
{
    for (;;) {
        MWiDestructorChain *first = NULL, *last = NULL;
        const u32 region_top = (u32)FS_GetOverlayAddress(ovi_ptr);
        const u32 image_bottom = region_top + FS_GetOverlayImageSize(ovi_ptr);
        const u32 region_bottom
                = image_bottom + (FS_GetOverlayTotalSize(ovi_ptr) - FS_GetOverlayImageSize(ovi_ptr));

        {
            OSIntrMode saved_psr = OS_DisableInterrupts();
            MWiDestructorChain* previous = NULL;
            MWiDestructorChain* base = __global_destructor_chain;
            MWiDestructorChain* cursor = base;

            while (cursor) {
                MWiDestructorChain* next = cursor->next;
                const u32 dtor = (u32)cursor->dtor;
                const u32 obj = (u32)cursor->obj;

                if (((dtor >= region_top) && (dtor < image_bottom))
                    || ((obj >= image_bottom) && (obj < region_bottom))) {
                    if (!last) {
                        first = cursor;
                    } else {
                        last->next = cursor;
                    }
                    if (base == cursor) {
                        base = __global_destructor_chain = next;
                    }
                    last = cursor, cursor->next = NULL;
                    if (previous) {
                        previous->next = next;
                    }
                } else {
                    previous = cursor;
                }
                cursor = next;
            }
            OS_RestoreInterrupts(saved_psr);
        }

        if (!first) {
            break;
        }

        do {
            MWiDestructorChain* next = first->next;
            if (first->dtor) {
                (*first->dtor)(first->obj);
            }
            first = next;
        } while (first);
    }

    _ISDbgLib_UnregistOverlayInfo(
            (ovi_ptr->target == MI_PROCESSOR_ARM9) ? OVERLAYPROC_ARM9 : OVERLAYPROC_ARM7,
            (u32)FS_GetOverlayAddress(ovi_ptr),
            FS_GetOverlayImageSize(ovi_ptr)
    );
}

BOOL FS_UnloadOverlayImage(FSOverlayInfo* ovi_ptr)
{
    FS_EndOverlay(ovi_ptr);
    return TRUE;
}

BOOL FS_UnloadOverlay(MIProcessor target, FSOverlayID id)
{
    {
        FSOverlayInfo ovi;
        if (!FS_LoadOverlayInfo(&ovi, target, id) || !FS_UnloadOverlayImage(&ovi))
            return FALSE;
    }
    return TRUE;
}

void FS_AttachOverlayTable(MIProcessor target, const void* pointer, u32 len_value)
{
    CARDRomRegion* const overlay_rec = (target == MI_PROCESSOR_ARM9) ? &g_fs_overlay_table9 : &g_fs_overlay_table7;

    if ((pointer != NULL) && (target == MI_PROCESSOR_ARM9)) {
        int bak_ovt_mode = DGT_SetOverlayTableMode(TRUE);
        if (!FSi_CompareDigest((const u8*)SDK_OVERLAYTABLE_DIGEST, (void*)pointer, (int)len_value)) {
            OS_Terminate();
        }
        DGT_SetOverlayTableMode(bak_ovt_mode);
    }

    {
        OSIntrMode saved_psr = OS_DisableInterrupts();

        overlay_rec->offset = (u32)pointer;
        overlay_rec->length = len_value;

        OS_RestoreInterrupts(saved_psr);
    }
}
