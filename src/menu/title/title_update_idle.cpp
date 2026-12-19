#include "base_types.h"
#include "menu/core/menu_state.h"
#include "menu/core/touch_state.h"
#include "menu/core/menu_work.h"
#include "menu/item/item_state.h"
#include "menu/gfx3d/menu_model.h"
#include "menu/core/menu_pad.h"
#include "nitro/pad/pad_input.h"
#include "nitro/fx/fx_coprocessor.h"
#include "menu/core/menu_input_lock.h"
#include "menu/core/menu.h"
#include "menu/title/title_screen.h"

#define TITLE_IDLE_WIGGLE_FIRST_TICK 40
#define TITLE_IDLE_WIGGLE_CYCLE 340
#define TITLE_IDLE_WIGGLE_VS_PHASE 70
#define TITLE_IDLE_WIGGLE_FILE_SELECT_PHASE 140
#define TITLE_IDLE_WIGGLE_MINIGAMES_PHASE 210
#define TITLE_WIGGLE_FRAMES 60

void title_update_idle(void)
{
    Ov007Model* model = g_menu_work->model;
    Ov007MenuState* step = g_menu_work->states[STATES_STEP];
    int previous_step = step->previous_state;
    int ticks = step->state_ticks;
    int leave = 0;

    if (previous_step == TITLE_SETTINGS && ticks == 0) {
        int anim;
        g_menu_work->states[STATES_BUTTONS]->requested_state = BUTTONS_TITLE;
        anim = (g_menu_work->figure_index == 1) ? 0x3d : 0x14;
        title_start_model_anim(MENU_MODEL_ANIM_IDLE, anim, MENU_MODEL_ANIM_FADE_FRAMES);
    }

    if (ticks >= TITLE_IDLE_WIGGLE_FIRST_TICK) {
        int phase = FX_ModS32(ticks - TITLE_IDLE_WIGGLE_FIRST_TICK, TITLE_IDLE_WIGGLE_CYCLE);
        Ov007Item* item;
        switch (phase) {
            case 0:
                item = g_menu_work->item_nodes[ITEM_NODE_BANNER]->item;
                item->wiggle_frames = TITLE_WIGGLE_FRAMES;
                item->wiggle_timer = item->wiggle_frames;
                break;
            case TITLE_IDLE_WIGGLE_VS_PHASE:
                item = g_menu_work->item_views[BUTTON_VS]->item;
                item->wiggle_frames = TITLE_WIGGLE_FRAMES;
                item->wiggle_timer = item->wiggle_frames;
                break;
            case TITLE_IDLE_WIGGLE_FILE_SELECT_PHASE:
                item = g_menu_work->item_views[BUTTON_FILE_SELECT]->item;
                item->wiggle_frames = TITLE_WIGGLE_FRAMES;
                item->wiggle_timer = item->wiggle_frames;
                break;
            case TITLE_IDLE_WIGGLE_MINIGAMES_PHASE:
                item = g_menu_work->item_views[BUTTON_MINIGAMES]->item;
                item->wiggle_frames = TITLE_WIGGLE_FRAMES;
                item->wiggle_timer = item->wiggle_frames;
                break;
        }
    }

    if (g_menu_work->item_views[BUTTON_SETTINGS]->item->fade == FX32_CONST(1.0)
        && input_lock_is_set(0) == 0) {
        Ov007Touch* touch = g_menu_work->touch;
        if (touch->cur.touch != 0 && touch->prev.touch == 0 && touch->released_frames >= 1) {
            leave = 1;
            g_menu_work->transition_mode = 1;
            title_start_model_anim(MENU_MODEL_ANIM_TAP, 0, MENU_MODEL_ANIM_FADE_FRAMES);
        } else {
            Ov007Pad* pad = g_menu_work->pad;
            if (pad->keys & PAD_BUTTON_B) {
                if (!(pad->prev_keys & PAD_BUTTON_B)) {
                    g_menu_work->transition_mode = 0;
                    leave = 1;
                }
            }
        }
    }

    if (leave != 0) {
        g_menu_work->states[STATES_STEP]->requested_state = TITLE_ZOOM;
        return;
    }

    {
        Ov007AnimPlayer* anim = model->bone_anim;
        if (anim->anim == -1)
            return;
        if (anim->frame != anim->frameCount - 0x22)
            return;
        menu_choose(MENU_CHOICE_REPLAY_OPENING);
    }
}
