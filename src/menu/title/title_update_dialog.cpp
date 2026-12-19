#include "base_types.h"
#include "menu/core/menu_state.h"
#include "menu/core/touch_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/menu_sound_ids.h"
#include "menu/core/settings_screen.h"
#include "menu/gfx2d/layer_slot.h"
#include "menu/core/menu_pad.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/core/menu_input_lock.h"
#include "menu/core/menu.h"
#include "menu/core/menu_sounds.h"
#include "menu/core/menu_message_window.h"
#include "menu/title/title_screen.h"

void title_update_dialog(void)
{
    if (g_menu_work->states[STATES_STEP]->state_ticks == 0) {
        g_menu_work->layer_slots[LAYER_SLOT_MAIN_TEXT]->layer->scroll(0, 0, 0);
        message_window_open(g_menu_work->settings->dialog_kind);
        title_start_model_anim(MENU_MODEL_ANIM_DIALOG, 0, MENU_MODEL_ANIM_FADE_FRAMES);
        input_lock_set(0);
    }

    switch (g_menu_work->states[STATES_STEP]->state_work) {
        case 0:
            if (message_window_is_shown() == 0)
                return;
            {
                Ov007Pad* pad = g_menu_work->pad;
                if ((pad->keys & ~pad->prev_keys) == 0) {
                    Ov007Touch* touch = g_menu_work->touch;
                    if (touch->cur.touch == 0)
                        return;
                    if (touch->prev.touch != 0)
                        return;
                    if (touch->released_frames < 1)
                        return;
                }
            }
            {
                Ov007Settings* settings = g_menu_work->settings;
                int files_failed = (settings->files_failed == 1);
                int minigames_failed = (settings->minigames_failed == 1);
                menu_sound_play(MENU_SOUND_COPY_CANCEL);
                if (files_failed) {
                    if (g_menu_work->pending_choice == MENU_CHOICE_FILE_SELECT) {
                        int failed = g_menu_work->callback(MENU_CMD_ERASE_UNUSED_FILES);
                        g_menu_work->settings->files_failed = failed;
                    }
                }
                if (minigames_failed) {
                    int failed = g_menu_work->callback(MENU_CMD_SAVE_MINIGAME_DATA);
                    g_menu_work->settings->minigames_failed = failed;
                }
                message_window_close();
                g_menu_work->states[STATES_STEP]->state_work = 1;
            }
            return;
        case 1:
            if (message_window_is_open() != 0)
                return;
            menu_choose(g_menu_work->pending_choice);
            return;
    }
}
