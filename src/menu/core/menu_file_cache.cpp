#include "base_types.h"
#include "nitro/os/os_cache_ops.h"
#include "engine/model/model_simple.h"
#include "engine/animation/frame_control.h"
#include "engine/model/model_texture_pattern.h"
#include "menu/core/menu_memory.h"
#include "menu/core/menu_file_ids.h"
#include "menu/core/menu_file_cache.h"

typedef void* (*Ov007FileLoad)(u16 id);
typedef void (*Ov007FileRelease)(void* file);

Ov007FileLoad g_file_cache_load_hook;
Ov007FileRelease g_file_cache_release_hook;
void* g_file_cache_slots[FILE_CACHE_SLOT_COUNT];

extern "C" void decompress_lz16(void* src, void* dst);

void file_cache_init(int load_value, int release_value)
{
    int i;
    for (i = 0; i < FILE_CACHE_SLOT_COUNT; i++) {
        g_file_cache_slots[i] = 0;
    }
    g_file_cache_load_hook = (Ov007FileLoad)load_value;
    g_file_cache_release_hook = (Ov007FileRelease)release_value;
}

void file_cache_release_all(void)
{
    int i;
    for (i = 0; i < FILE_CACHE_SLOT_COUNT; i++)
        file_cache_release(i);
    g_file_cache_load_hook = 0;
    g_file_cache_release_hook = 0;
}

void* file_cache_get(int idx)
{
    if (idx == FILE_CACHE_NONE) {
        return 0;
    }
    if (g_file_cache_slots[idx] == 0) {
        void* obj;
        g_file_cache_slots[idx] = g_file_cache_load_hook(g_file_cache_file_ids[idx]);
        obj = g_file_cache_slots[idx];
        switch (idx) {
            case FILE_CACHE_D_2D_TOUCH_SELECT_4BIT_E_NCG_BIN:
            case FILE_CACHE_D_2D_TOUCH_SELECT_4BIT_F_NCG_BIN:
            case FILE_CACHE_D_2D_TOUCH_SELECT_4BIT_G_NCG_BIN:
            case FILE_CACHE_D_2D_TOUCH_SELECT_4BIT_S_NCG_BIN:
            case FILE_CACHE_D_2D_TOUCH_SELECT_4BIT_I_NCG_BIN:
            case FILE_CACHE_D_2D_BTM_ICON_NCG_BIN: {
                u32 hv = (*((u32*)obj)) >> 8;
                void* dst = menu_mem_alloc(0, hv);
                decompress_lz16(obj, dst);
                g_file_cache_release_hook(obj);
                DC_StoreRange(dst, hv);
                g_file_cache_slots[idx] = dst;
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
                dExtSimpleModel_c::update_file_offsets(*(BMDFile*)obj);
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
                dExtFrameCtrl_c::update_file_offsets(*(BCAFile*)obj);
                break;

            case FILE_CACHE_FACE_DEMO_MARIO_BTP:
            case FILE_CACHE_FACE_DEMO_BLEND_MARIO_BTP:
            case FILE_CACHE_FACE_DEMO_WAIT_MARIO_BTP:
            case FILE_CACHE_FACE_DEMO_YOSHI_BTP:
            case FILE_CACHE_FACE_DEMO_BLEND_YOSHI_BTP:
            case FILE_CACHE_FACE_DEMO_WAIT_YOSHI_BTP:
                dExtAnmTexPat_c::update_file_offsets(*(BTPFile*)obj);
                break;

            default:
                break;
        }
    }
    return g_file_cache_slots[idx];
}

void file_cache_release(int idx)
{
    void* file = g_file_cache_slots[idx];
    if (file == 0)
        return;
    g_file_cache_release_hook(file);
    g_file_cache_slots[idx] = 0;
}

extern const u16 g_file_cache_file_ids[FILE_CACHE_SLOT_COUNT] = {
    65535, 646, 656, 649, 645,  640,   642,   651,   655,   643,   653,   648,   650, 626, 659, 660,
    647,   641, 652, 657, 644,  654,   631,   658,   636,   627,   637,   628,   639, 630, 638, 629,
    632,   633, 635, 634, 2054, 38926, 40973, 41997, 43021, 45069, 44045, 38919, 553, 554,
};
