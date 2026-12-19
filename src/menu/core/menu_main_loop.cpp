#include "base_types.h"
#include "nitro/gx/gx_2d.h"
#include "menu/core/menu_work.h"
#include "menu/core/menu_display.h"
#include "menu/core/settings_screen.h"
#include "menu/core/touch_state.h"
#include "nitro/cp/cp_state.h"
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_display.h"
#include "menu/core/menu_memory.h"
#include "engine/model/model_simple.h"
#include "menu/core/menu_cursor.h"
#include "menu/core/figure_view.h"
#include "menu/core/menu_file_cache.h"
#include "menu/core/menu.h"
#include "menu/core/menu_effects.h"
#include "menu/core/menu_graphics.h"
#include "menu/core/menu_main_loop.h"
#include "menu/core/menu_sounds.h"
#include "menu/core/menu_message_window.h"
#include "menu/core/menu_screen_fade.h"
#include "menu/core/menu_touch_input.h"

#define MENU_BOOT_STROKE0_MASK  0x06
#define MENU_BOOT_STROKE0_SHIFT 1
#define MENU_BOOT_STROKE1_MASK  0x18
#define MENU_BOOT_STROKE1_SHIFT 3

#define MENU_BLEND_ALL_PLANES 0x3f
#define MENU_BLEND_FULL       16

int s_frame_ready;

int MenuMenuHooks::start_menu(MenuBootArgs* boot_args)
{
    int flags;

    s_frame_ready = 0;
    menu_init3_d_engine();
    menu_mem_set_alloc_hook(this->alloc);
    menu_mem_set_free_hook(this->free);
    menu_mem_set_max_alloc_size_hook(this->query);
    menu_stamp_data_magic();
    file_cache_init(this->file_load, this->file_release);
    menu_gfx_reset_vram();
    menu_gfx_init_main_engine();
    menu_gfx_init_sub_engine();
    menu_gfx_set_bg_mode(MENU_BGMODE_TITLE);
    initialise_render_state();
    G2_SetBlendBrightness(MENU_BLEND_ALL_PLANES, -MENU_BLEND_FULL);
    G2S_SetBlendBrightness(MENU_BLEND_ALL_PLANES, -MENU_BLEND_FULL);
    GX_SetVisiblePlane(0);
    GXS_SetVisiblePlane(0);
    GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);
    work_create();
    g_menu_work->settings->boot_args = boot_args;
    g_menu_work->callback = this->callback;
    cursor_create();
    menu_sound_create();
    message_window_create(
            (int)g_menu_work->cameras[1],
            (int)g_menu_work->textures[MENU_TEXTURE_COUNT - 1],
            g_menu_work->settings->language
    );
    menu_effect_create();
    screen_fade_create();
    particle_sprites_create();
    menu_reset_visit();
    flags = boot_args->boot_flags;
    g_menu_work->next_figure_index = flags & 1;
    g_menu_work->strokeStage[0] = (flags & MENU_BOOT_STROKE0_MASK) >> MENU_BOOT_STROKE0_SHIFT;
    g_menu_work->strokeStage[1] = (flags & MENU_BOOT_STROKE1_MASK) >> MENU_BOOT_STROKE1_SHIFT;
    s_frame_ready = 1;
    return 1;
}

int menu_update(u16 x, u16 y, u16 touch, u16 validity, int keys)
{
    TPData sample;
    int choice = 0;

    s_frame_ready = 0;
    g_menu_work->pad->refresh_frame((u16*)&keys);
    sample.x = x;
    sample.y = y;
    sample.touch = touch;
    sample.validity = validity;
    cursor_update(&sample);
    touch_update(g_menu_work->touch, &sample);
    menu_sound_update_loops();
    menu_update_screens();
    if (g_menu_work->choice_ready != 0 || g_menu_work->pending_choice == 1)
        choice = g_menu_work->pending_choice;
    return choice;
}

int menu_draw(void)
{
    menu_draw3_d();
    display_draw_oam(g_menu_work->display);
    g_menu_work->frameCount++;
    s_frame_ready = 1;
    return 1;
}

int menu_shutdown(void)
{
    MenuWork* work = g_menu_work;
    int flags = work->next_figure_index;
    unsigned int strokeBits = (work->strokeStage[0] << MENU_BOOT_STROKE0_SHIFT)
            | (work->strokeStage[1] << MENU_BOOT_STROKE1_SHIFT);

    s_frame_ready = 0;
    flags |= strokeBits;
    if (work->pending_choice != MENU_CHOICE_UNUSED_A && work->pending_choice != MENU_CHOICE_UNUSED_B
        && work->choice_ready != 0) {
        G2_SetBlendBrightness(MENU_BLEND_ALL_PLANES, MENU_BLEND_FULL);
        G2S_SetBlendBrightness(MENU_BLEND_ALL_PLANES, MENU_BLEND_FULL);
        GX_SetVisiblePlane(0);
        GXS_SetVisiblePlane(0);
    } else {
        G2_SetBlendBrightness(GX_BLEND_PLANEMASK_BD, -MENU_BLEND_FULL);
        G2S_SetBlendBrightness(GX_BLEND_PLANEMASK_BD, -MENU_BLEND_FULL);
    }
    work_destroy();
    cursor_destroy();
    menu_effect_destroy();
    menu_sound_destroy();
    message_window_destroy();
    screen_fade_destroy();
    particle_sprites_destroy();
    file_cache_release_all();
    return flags;
}

int menu_update_display(void)
{
    CPContext cpContext;
    if (s_frame_ready != 0) {
        CP_SaveContext(&cpContext);
        screen_fade_update();
        if (g_menu_work->pending_capture != 0) {
            menu_gfx_start_capture();
            g_menu_work->pending_capture = 0;
        }
        if (g_menu_work->pending_bg_mode != 0) {
            menu_gfx_set_bg_mode(g_menu_work->pending_bg_mode);
            g_menu_work->pending_bg_mode = 0;
        }
        display_upload();
        CPi_RestoreContext(&cpContext);
    }
    return 1;
}
