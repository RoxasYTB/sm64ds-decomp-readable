//cpp
/* dsmt_file_cache -- ov007 unit: 4 functions and the file-cache bss
 * (gFileCacheLoadHook up to gChoiceState).
 *
 * The title menu's file cache. ov007 is the title and file-select menu
 * program that dScDSMT_c hosts; outside dScDSMT_c it has no ROM RTTI or
 * vtable, so no class name is claimed; the file is named after
 * its module.
 *
 * What the code does. The module keeps 0x2e file slots,
 * gFileCacheSlots, and the pair of callbacks that load and release a
 * file, gFileCacheLoadHook and gFileCacheReleaseHook. FileCache_Init
 * empties the slots and installs the callbacks; FileCache_Get returns
 * slot idx, loading it on first use through the load callback with the
 * file id from gFileCacheFileIds[idx]. On a load it prepares the file:
 * slots 0x26..0x2a and 0x2c are LZ16-compressed and are decompressed into
 * a new buffer (the compressed file is released), and the model,
 * animation and texture-pattern slots have their file offsets resolved.
 * FileCache_Release releases one slot and FileCache_ReleaseAll releases
 * them all and clears the callbacks.
 *
 * Edges: the bss words are referenced by these
 * four functions and nothing else in the overlay. The previous function,
 * Cursor_TouchItem, belongs to the module of bss sCursor (dsmt_cursor); the next one, ItemView_DrawNumber, touches none of this
 * module's data.
 *
 * Emission order: mwccarm 2004/b56 emits one .text section per function in
 * the reverse of source order, so the highest-address function is written
 * first here and the functions come out in ROM order.
 *
 */
#include "types.h"
#include "nitro/os/cache.h"
#include "dExtSimpleModel_c.h"
#include "dExtFrameCtrl_c.h"
#include "dExtAnmTexPat_c.h"
#include "Ov007MenuMem.h"
#include "file_cache_ids.h"

typedef void *(*Ov007FileLoad)(u16 id);
typedef void (*Ov007FileRelease)(void *file);

Ov007FileLoad gFileCacheLoadHook;
Ov007FileRelease gFileCacheReleaseHook;
void *gFileCacheSlots[FILE_CACHE_SLOT_COUNT];
/* the file id each slot loads */
extern const u16 gFileCacheFileIds[];

extern "C" void DecompressLZ16(void *src, void *dst);

extern "C" void FileCache_Release(int idx);

/* Empties every slot and installs the caller's load and release hooks. */
void FileCache_Init(int load, int release) {
    int i;
    for (i = 0; i < FILE_CACHE_SLOT_COUNT; i++) {
        gFileCacheSlots[i] = 0;
    }
    gFileCacheLoadHook = (Ov007FileLoad)load;
    gFileCacheReleaseHook = (Ov007FileRelease)release;
}

/* Releases every slot and clears both hooks. */
void FileCache_ReleaseAll(void) {
    int i;
    for (i = 0; i < FILE_CACHE_SLOT_COUNT; i++)
        FileCache_Release(i);
    gFileCacheLoadHook = 0;
    gFileCacheReleaseHook = 0;
}

/* Returns file-cache slot idx, loading and preparing it on first use (slot 0 is none). */
extern "C" void *FileCache_Get(int idx) {
    if (idx == FILE_CACHE_NONE) {
        return 0;
    }
    if (gFileCacheSlots[idx] == 0) {
        void *obj;
        gFileCacheSlots[idx] = gFileCacheLoadHook(gFileCacheFileIds[idx]);
        obj = gFileCacheSlots[idx];
        switch (idx) {
        case FILE_CACHE_D_2D_TOUCH_SELECT_4BIT_E_NCG_BIN:
        case FILE_CACHE_D_2D_TOUCH_SELECT_4BIT_F_NCG_BIN:
        case FILE_CACHE_D_2D_TOUCH_SELECT_4BIT_G_NCG_BIN:
        case FILE_CACHE_D_2D_TOUCH_SELECT_4BIT_S_NCG_BIN:
        case FILE_CACHE_D_2D_TOUCH_SELECT_4BIT_I_NCG_BIN:
        case FILE_CACHE_D_2D_BTM_ICON_NCG_BIN: {
            /* LZ16 header: the decompressed size in the top 24 bits */
            u32 hv = (*((u32 *)obj)) >> 8;
            void *dst = MenuMem_Alloc(0, hv);
            DecompressLZ16(obj, dst);
            gFileCacheReleaseHook(obj);
            DC_StoreRange(dst, hv);
            gFileCacheSlots[idx] = dst;
        } break;

        case FILE_CACHE_FACE_DEMO_MARIO_BMD:
        case FILE_CACHE_FACE_DEMO_YOSHI_BMD:
        case FILE_CACHE_FACE_DEMO_MARIOSTAR_BMD:
        case FILE_CACHE_TEXBANK_E_BMD:
        case FILE_CACHE_TEXBANK_F_BMD:
        case FILE_CACHE_TEXBANK_G_BMD:
        case FILE_CACHE_TEXBANK_S_BMD:
        case FILE_CACHE_TEXBANK_I_BMD:
        case FILE_CACHE_WIPE_STAR_BMD:
            dExtSimpleModel_c::UpdateFileOffsets(*(BMD_File *)obj);
            break;

        case FILE_CACHE_FACE_DEMO_MARIO_BCA:
        case FILE_CACHE_FACE_DEMO_BLEND_MARIO_BCA:
        case FILE_CACHE_FACE_DEMO_BLEND_MARIO_F_BCA:
        case FILE_CACHE_FACE_DEMO_WAIT_MARIO_BCA:
        case FILE_CACHE_FACE_DEMO_YOSHI_BCA:
        case FILE_CACHE_FACE_DEMO_BLEND_YOSHI_BCA:
        case FILE_CACHE_FACE_DEMO_WAIT_YOSHI_BCA:
        case FILE_CACHE_FACE_DEMO_MARIOSTAR_BCA:
        case FILE_CACHE_FACE_DEMO_SMALL_YOSHISTAR_BCA:
        case FILE_CACHE_FACE_DEMO_BIG_YOSHISTAR_U_BCA:
        case FILE_CACHE_OPENING_STAR_BCA:
        case FILE_CACHE_OPENING_STAR_SHORT_BCA:
            dExtFrameCtrl_c::UpdateFileOffsets(*(BCA_File *)obj);
            break;

        case FILE_CACHE_FACE_DEMO_MARIO_BTP:
        case FILE_CACHE_FACE_DEMO_BLEND_MARIO_BTP:
        case FILE_CACHE_FACE_DEMO_WAIT_MARIO_BTP:
        case FILE_CACHE_FACE_DEMO_YOSHI_BTP:
        case FILE_CACHE_FACE_DEMO_BLEND_YOSHI_BTP:
        case FILE_CACHE_FACE_DEMO_WAIT_YOSHI_BTP:
            dExtAnmTexPat_c::UpdateFileOffsets(*(BTP_File *)obj);
            break;

        default:
            break;
        }
    }
    return gFileCacheSlots[idx];
}

/* Releases slot idx if it is loaded. */
void FileCache_Release(int idx) {
    void *file = gFileCacheSlots[idx];
    if (file == 0)
        return;
    gFileCacheReleaseHook(file);
    gFileCacheSlots[idx] = 0;
}

extern const u16 gFileCacheFileIds[FILE_CACHE_SLOT_COUNT] = {
    65535, 646, 656, 649, 645,  640,   642,   651,   655,   643,   653,   648,   650, 626, 659, 660,
    647,   641, 652, 657, 644,  654,   631,   658,   636,   627,   637,   628,   639, 630, 638, 629,
    632,   633, 635, 634, 2054, 38926, 40973, 41997, 43021, 45069, 44045, 38919, 553, 554,
};
