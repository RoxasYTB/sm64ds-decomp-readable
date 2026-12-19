#include "menu/core/menu_state.h"
#include "menu/core/touch_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/menu_sound_ids.h"
#include "menu/core/settings_screen.h"
#include "menu/core/menu_pad.h"
#include "nitro/os/os_cpu_mode.h"
#include "menu/file_select/file_select.h"
#include "menu/core/menu_input_lock.h"
#include "menu/item/item_viewer.h"
#include "menu/core/menu_sounds.h"
#include "menu/core/menu_message_window.h"

enum CopyPhase {
    COPY_PICK_SOURCE = 0,
    COPY_PICK_TARGET = 1,
    COPY_EMPTY_NOTICE = 2,
    COPY_CONFIRM_OVERWRITE = 3
};

enum CopyRunPhase {
    COPY_RUN_START = 0,
    COPY_RUN_DONE = 1,
    COPY_RUN_FAILED = 2,
    COPY_RUN_WAIT_PRESS = 3,
    COPY_RUN_WAIT_CLOSE = 4
};

void file_select_update_copy(void)
{
    Ov007Work* work = g_menu_work;
    Ov007MenuState* step = work->states[STATES_STEP];
    int step_id = step->current_state;
    int ticks = step->state_ticks;
    unsigned char* file_used = work->settings->boot_args->file_used;

    switch (step_id) {
        case FILE_COPY_PICK:
            if (ticks == 0) {
                input_lock_clear(0);
                file_select_reset_slot_choice();
                g_menu_work->states[STATES_BUTTONS]->requested_state = BUTTONS_COPY;
            }
            switch (step->state_work) {
                case COPY_PICK_SOURCE: {
                    int source = g_menu_work->selected_slot;
                    if (source == -1)
                        return;
                    if (file_used[source] != 0) {
                        step->state_work = COPY_PICK_TARGET;
                        return;
                    }
                    message_window_open(MSGWIN_EMPTY_FILE);
                    g_menu_work->selected_slot = -1;
                    step->state_work = COPY_EMPTY_NOTICE;
                    return;
                }
                case COPY_PICK_TARGET: {
                    int source = g_menu_work->selected_slot;
                    if (source == -1) {
                        step->state_work = COPY_PICK_SOURCE;
                        input_lock_clear(0);
                        return;
                    }
                    {
                        int target = g_menu_work->target_slot;
                        if (target == -1)
                            return;
                        if (file_used[target] == 0) {
                            step->requested_state = FILE_COPY_RUN;
                            return;
                        }
                        choice_open(MSGWIN_COPY_CONFIRM);
                        step->state_work = COPY_CONFIRM_OVERWRITE;
                        return;
                    }
                }
                case COPY_EMPTY_NOTICE:
                    if (message_window_is_open() == 0)
                        step->state_work = COPY_PICK_SOURCE;
                    return;
                case COPY_CONFIRM_OVERWRITE:
                    if (choice_get_result() == CHOICE_YES) {
                        step->requested_state = FILE_COPY_RUN;
                        input_lock_set(0);
                        return;
                    }
                    if (choice_get_result() != CHOICE_NO)
                        return;
                    g_menu_work->target_slot = -1;
                    step->state_work = COPY_PICK_SOURCE;
                    return;
            }
            break;

        case FILE_COPY_RUN:
            if (ticks == 0) {
                input_lock_set(0);
                message_window_open(MSGWIN_COPYING);
            }
            switch (step->state_work) {
                case COPY_RUN_START: {
                    int result;
                    if (message_window_is_shown() == 0)
                        return;
                    result = g_menu_work->callback(((int(*)[3])s_copy_target_item_ids
                    )[g_menu_work->selected_slot][g_menu_work->target_slot]);
                    file_select_count_stars();
                    switch (result) {
                        case SAVE_OK:
                            step->state_work = COPY_RUN_DONE;
                            return;
                        case SAVE_FAILED:
                            step->state_work = COPY_RUN_FAILED;
                            return;
                        case SAVE_CARD_ERROR:
                            OS_Terminate();
                            return;
                    }
                    return;
                }
                case COPY_RUN_DONE:
                case COPY_RUN_FAILED: {
                    int copied;
                    if (message_window_is_open() != 0)
                        return;
                    copied = (step->state_work == COPY_RUN_DONE);
                    message_window_open(
                            copied ? MSGWIN_COPY_DONE : g_menu_work->target_slot + MSGWIN_COPY_FAILED_FILE_A
                    );
                    g_menu_work->target_slot = -1;
                    g_menu_work->selected_slot = g_menu_work->target_slot;
                    step->state_work = copied ? COPY_RUN_WAIT_CLOSE : COPY_RUN_WAIT_PRESS;
                    return;
                }
                case COPY_RUN_WAIT_PRESS:
                    if (message_window_is_shown() == 0)
                        return;
                    {
                        Ov007Pad* pad = g_menu_work->pad;
                        unsigned short prev_keys = pad->prev_keys;
                        unsigned short keys = pad->keys;
                        if ((keys & ~prev_keys) == 0) {
                            Ov007Touch* touch = g_menu_work->touch;
                            if (touch->cur.touch == 0)
                                return;
                            if (touch->prev.touch != 0)
                                return;
                            if (touch->released_frames < 1)
                                return;
                        }
                        menu_sound_play(MENU_SOUND_COPY_CANCEL);
                        message_window_close();
                        step->state_work = COPY_RUN_WAIT_CLOSE;
                        return;
                    }
                case COPY_RUN_WAIT_CLOSE:
                    if (message_window_is_open() == 0)
                        step->requested_state = FILE_COPY_PICK;
                    return;
            }
            break;
    }
}
