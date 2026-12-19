#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "menu/core/menu_state.h"
#include "menu/core/touch_state.h"
#include "menu/core/menu_work.h"
#include "menu/item/item_state.h"
#include "menu/gfx2d/layer_slot.h"
#include "menu/core/menu_pad.h"
#include "menu/gfx3d/figure_model.h"
#include "menu/gfx3d/menu_model.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/progress_fraction.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/core/menu.h"
#include "menu/core/menu_sounds.h"
#include "menu/core/menu_message_window.h"
#include "menu/core/menu_screen_fade.h"
#include "menu/title/title_screen.h"

void title_update_opening(void) {
    Ov007Model *model;
    int ticks;
    int done;
    int start_fade;
    int no_save_files;
    Ov007Work *work;

    done = 0;
    start_fade = 0;
    work = g_menu_work;
    model = work->figure->model;
    ticks = work->states[STATES_STEP]->state_ticks;
    no_save_files = menu_is_first_boot_with_no_save();

    if (ticks == 0) {
        request_screen_fade(4, 6, 0);
        camera_apply_preset(4);
        g_menu_work->figure->update = title_opening_figure_hook;
        g_menu_work->figure->start_anim(1, 0);
        g_menu_work->figure->hold_anim();
        g_menu_work->layer_slots[6]->layer->scroll(0, 0, 0);
        menu_text_clear_main_plane();
        model->scale.z = (menu_is_first_boot_with_no_save() == 0) ? 0xDAC : 0x1770;
        model->scale.y = model->scale.z;
        model->scale.x = model->scale.y;
    }
    if (ticks == 1) {
        if (no_save_files != 0) {
            menu_sound_play(0x32);
            g_menu_work->item_nodes[8]->item->state->requested_state = ITEM_SHOWN;
        } else {
            menu_sound_play(0x33);
        }
    }
    if (ticks == 30) {
        request_screen_fade(7, 0x18, 0);
    }
    if (g_menu_work->figure->update == 0) {
        if (model->bone_anim->state != 0) {
            g_menu_work->figure->start_anim(1, 0);
        } else if (no_save_files != 0) {
            int shrink = range_ratio(model->bone_anim->frame, 0x10, 0x14);
            model->scale.z = 0x1770 - FX_MUL(shrink, 0x9C4);
            model->scale.y = model->scale.z;
            model->scale.x = model->scale.y;
        }
    }
    if (model->bone_anim->anim != -1 &&
        model->bone_anim->frame == model->bone_anim->frameCount - 0x1F) {
        start_fade = 1;
    } else if (model->bone_anim->anim != -1 &&
               model->bone_anim->frame == model->bone_anim->frameCount - 6) {
        done = 1;
    }
    if (((g_menu_work->pad->keys & ~g_menu_work->pad->prev_keys) ||
         (g_menu_work->touch->cur.touch != 0 && g_menu_work->touch->prev.touch == 0)) &&
        ticks >= 4 && no_save_files == 0 && model->bone_anim->anim != -1 &&
        model->bone_anim->frame <= model->bone_anim->frameCount - 0x1F) {
        done = 1;
        start_fade = 1;
        if (no_save_files != 0) {
            menu_sound_stop(0x32, 0x1E);
        } else {
            menu_sound_stop(0x33, 0x1E);
        }
        g_menu_work->figure->hold_anim();
        model->bone_anim->frame_pos = (model->bone_anim->frameCount - 1) << 12;
    }
    if (start_fade != 0) {
        request_screen_fade(3, 0xA, 0);
    }
    if (done == 0) {
        return;
    }
    title_reset_panels();
    g_menu_work->states[STATES_STEP]->requested_state = TITLE_SHORT_OPENING;
    g_menu_work->figure->update = 0;
    model->scale.z = FX32_ONE;
    model->scale.y = model->scale.z;
    model->scale.x = model->scale.y;
    g_menu_work->item_nodes[8]->item->state->requested_state = ITEM_HIDDEN;
}
