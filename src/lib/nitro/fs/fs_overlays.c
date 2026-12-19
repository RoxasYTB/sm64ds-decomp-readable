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

void FS_ClearOverlayImage(FSOverlayInfo* p_ovi)
{
    u8* const addr = FS_GetOverlayAddress(p_ovi);
    const u32 image_size = FS_GetOverlayImageSize(p_ovi);
    const u32 total_size = FS_GetOverlayTotalSize(p_ovi);
    IC_InvalidateRange(addr, total_size);
    DC_InvalidateRange(addr, total_size);
    MI_CpuFill8(addr + image_size, 0, total_size - image_size);
}

FSFileID FS_GetOverlayFileID(const FSOverlayInfo* p_ovi)
{
    FSFileID ret;
    ret.arc = &g_fs_rom_archive;
    ret.file_id = p_ovi->header.file_id;
    return ret;
}

BOOL FSi_LoadOverlayInfoCore(
        FSOverlayInfo* p_ovi,
        MIProcessor target,
        FSOverlayID id,
        FSArchive* p_arc,
        u32 offset_arm9,
        u32 len_arm9,
        u32 offset_arm7,
        u32 len_arm7
)
{
    CARDRomRegion pr[1];
    u32 pos;

    if (target == MI_PROCESSOR_ARM9) {
        pr->offset = offset_arm9;
        pr->length = len_arm9;
    } else {
        pr->offset = offset_arm7;
        pr->length = len_arm7;
    }

    pos = (u32)id * sizeof(FSOverlayInfoHeader);

    if (pos >= pr->length) {
        return FALSE;
    } else {
        FSFile file[1];
        FS_InitFile(file);
        FS_OpenFileDirect(file, p_arc, pr->offset + pos, pr->offset + pr->length, (u32)~0);
        FS_ReadFile(file, p_ovi, sizeof(FSOverlayInfoHeader));
        FS_CloseFile(file);
        p_ovi->target = target;
    }

    return TRUE;
}

BOOL FS_LoadOverlayInfo(FSOverlayInfo* p_ovi, MIProcessor target, FSOverlayID id)
{
    CARDRomRegion* const pr = (target == MI_PROCESSOR_ARM9) ? &g_fs_overlay_table9 : &g_fs_overlay_table7;

    if (pr->offset) {
        const u32 pos = (u32)id * sizeof(FSOverlayInfoHeader);

        if (pos >= pr->length) {
            return FALSE;
        } else {
            MI_CpuCopy8((const void*)(pr->offset + pos), p_ovi, sizeof(FSOverlayInfoHeader));
            p_ovi->target = target;
            return TRUE;
        }
    } else {
        const CARDRomRegion* const p_ovt9 = CARD_GetRomRegionOVT(MI_PROCESSOR_ARM9);
        const CARDRomRegion* const p_ovt7 = CARD_GetRomRegionOVT(MI_PROCESSOR_ARM7);
        return FSi_LoadOverlayInfoCore(
                p_ovi,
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

int FSi_CompareDigest(const u8* spec_digest, void* src, int len)
{
    int i;
    u8 digest[FS_OVERLAY_DIGEST_SIZE];
    u8 digest_key[FS_DIGEST_KEY_SIZE];

    MI_CpuFill8(digest, 0, sizeof(digest));
    MI_CpuCopy8(s_fs_digest_key_ptr, digest_key, (u32)s_fs_digest_key_len);
    DGT_Hash2CalcHmac(digest, src, len, digest_key, s_fs_digest_key_len);

    for (i = 0; i < sizeof(digest); i += sizeof(u32)) {
        if (*(const u32*)(digest + i) != *(const u32*)(spec_digest + i))
            break;
    }

    return (i == sizeof(digest));
}

void FS_StartOverlay(FSOverlayInfo* p_ovi)
{
    const u32 flag = p_ovi->header.flag;
    u32 rare_size = (flag & FS_OVERLAY_FLAG_COMP) ? p_ovi->header.compressed : p_ovi->header.ram_size;

    if (MB_IsMultiBootChild()) {
        BOOL ret = FALSE;

        if ((flag & FS_OVERLAY_FLAG_AUTH) != 0) {
            const u32 odt_max = (u32)((SDK_OVERLAY_DIGEST_END - SDK_OVERLAY_DIGEST) / FS_OVERLAY_DIGEST_SIZE);
            if (p_ovi->header.id < odt_max) {
                const u8* spec_digest = (SDK_OVERLAY_DIGEST + FS_OVERLAY_DIGEST_SIZE * p_ovi->header.id);
                ret = FSi_CompareDigest(spec_digest, p_ovi->header.ram_address, (int)rare_size);
            }
        }
        if (!ret) {
            MI_CpuClear8(p_ovi->header.ram_address, rare_size);
            OS_Terminate();
            return;
        }
    }

    if ((p_ovi->header.flag & FS_OVERLAY_FLAG_COMP) != 0) {
        MIi_UncompressBackward(p_ovi->header.ram_address + rare_size);
    }

    {
        FSOverlayInitFunc* p = p_ovi->header.sinit_init;
        FSOverlayInitFunc* q = p_ovi->header.sinit_init_end;

        for (; p < q; ++p) {
            if (*p)
                (**p)();
        }
    }
}

void FS_EndOverlay(FSOverlayInfo* p_ovi)
{
    for (;;) {
        MWiDestructorChain *head = NULL, *tail = NULL;
        const u32 region_top = (u32)FS_GetOverlayAddress(p_ovi);
        const u32 image_bottom = region_top + FS_GetOverlayImageSize(p_ovi);
        const u32 region_bottom
                = image_bottom + (FS_GetOverlayTotalSize(p_ovi) - FS_GetOverlayImageSize(p_ovi));

        {
            OSIntrMode bak_psr = OS_DisableInterrupts();
            MWiDestructorChain* prev = NULL;
            MWiDestructorChain* base = __global_destructor_chain;
            MWiDestructorChain* p = base;

            while (p) {
                MWiDestructorChain* next = p->next;
                const u32 dtor = (u32)p->dtor;
                const u32 obj = (u32)p->obj;

                if (((dtor >= region_top) && (dtor < image_bottom))
                    || ((obj >= image_bottom) && (obj < region_bottom))) {
                    if (!tail) {
                        head = p;
                    } else {
                        tail->next = p;
                    }
                    if (base == p) {
                        base = __global_destructor_chain = next;
                    }
                    tail = p, p->next = NULL;
                    if (prev) {
                        prev->next = next;
                    }
                } else {
                    prev = p;
                }
                p = next;
            }
            OS_RestoreInterrupts(bak_psr);
        }

        if (!head) {
            break;
        }

        do {
            MWiDestructorChain* next = head->next;
            if (head->dtor) {
                (*head->dtor)(head->obj);
            }
            head = next;
        } while (head);
    }

    _ISDbgLib_UnregistOverlayInfo(
            (p_ovi->target == MI_PROCESSOR_ARM9) ? OVERLAYPROC_ARM9 : OVERLAYPROC_ARM7,
            (u32)FS_GetOverlayAddress(p_ovi),
            FS_GetOverlayImageSize(p_ovi)
    );
}

BOOL FS_UnloadOverlayImage(FSOverlayInfo* p_ovi)
{
    FS_EndOverlay(p_ovi);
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

void FS_AttachOverlayTable(MIProcessor target, const void* ptr, u32 len)
{
    CARDRomRegion* const pr = (target == MI_PROCESSOR_ARM9) ? &g_fs_overlay_table9 : &g_fs_overlay_table7;

    if ((ptr != NULL) && (target == MI_PROCESSOR_ARM9)) {
        int bak_ovt_mode = DGT_SetOverlayTableMode(TRUE);
        if (!FSi_CompareDigest((const u8*)SDK_OVERLAYTABLE_DIGEST, (void*)ptr, (int)len)) {
            OS_Terminate();
        }
        DGT_SetOverlayTableMode(bak_ovt_mode);
    }

    {
        OSIntrMode bak_psr = OS_DisableInterrupts();

        pr->offset = (u32)ptr;
        pr->length = len;

        OS_RestoreInterrupts(bak_psr);
    }
}
