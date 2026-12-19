#include "base_types.h"
#include "nitro/os/os_cache_ops.h"
#include "engine/model/model_simple.h"
#include "engine/animation/frame_control.h"
#include "engine/model/model_texture_pattern.h"
#include "menu/core/menu_memory.h"
#include "menu/core/menu_file_ids.h"
#include "menu/core/menu_file_cache.h"

typedef void *(*Ov007FileLoad)(u16 id);
typedef void (*Ov007FileRelease)(void *file);

Ov007FileLoad gFileCacheLoadHook;
Ov007FileRelease gFileCacheReleaseHook;
void *gFileCacheSlots[FILE_CACHE_SLOT_COUNT];

extern "C" void DecompressLZ16(void *src, void *dst);

void FileCache_Init(int load, int release) {
    int i;
    for (i = 0; i < FILE_CACHE_SLOT_COUNT; i++) {
        gFileCacheSlots[i] = 0;
    }
    gFileCacheLoadHook = (Ov007FileLoad)load;
    gFileCacheReleaseHook = (Ov007FileRelease)release;
}

void FileCache_ReleaseAll(void) {
    int i;
    for (i = 0; i < FILE_CACHE_SLOT_COUNT; i++)
        FileCache_Release(i);
    gFileCacheLoadHook = 0;
    gFileCacheReleaseHook = 0;
}

void *FileCache_Get(int idx) {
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
