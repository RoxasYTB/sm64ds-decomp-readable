#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/settings_screen.h"
#include "nitro/os/os_cpu_mode.h"
#include "menu/file_select/file_select.h"
#include "menu/core/menu_input_lock.h"
#include "menu/item/item_viewer.h"
#include "menu/core/menu_message_window.h"

enum ErasePhase {
    ERASE_PICK = 0,
    ERASE_EMPTY_NOTICE = 1,
    ERASE_CONFIRM = 2
};

enum EraseRunPhase {
    ERASE_RUN_START = 0,
    ERASE_RUN_DONE = 1,
    ERASE_RUN_FAILED = 2,
    ERASE_RUN_WAIT_CLOSE = 3
};

void file_select_update_erase(void)
{
    Ov007Work* work = g_menu_work;
    Ov007MenuState* step = work->states[STATES_STEP];
    int step_id = step->current_state;
    int ticks = step->state_ticks;
    unsigned char* file_used = work->settings->boot_args->file_used;

    switch (step_id) {
        case FILE_ERASE_PICK:
            if (ticks == 0) {
                input_lock_clear(0);
                file_select_reset_slot_choice();
                g_menu_work->states[STATES_BUTTONS]->requested_state = BUTTONS_ERASE;
            }
            switch (step->state_work) {
                case ERASE_PICK: {
                    int slot = g_menu_work->selected_slot;
                    if (slot == -1)
                        return;
                    if (file_used[slot] == 0) {
                        message_window_open(MSGWIN_EMPTY_FILE);
                        g_menu_work->selected_slot = -1;
                        step->state_work = ERASE_EMPTY_NOTICE;
                    } else {
                        choice_open(MSGWIN_ERASE_CONFIRM);
                        step->state_work = ERASE_CONFIRM;
                    }
                    return;
                }
                case ERASE_EMPTY_NOTICE:
                    if (message_window_is_open() == 0)
                        step->state_work = ERASE_PICK;
                    return;
                case ERASE_CONFIRM:
                    if (choice_get_result() == CHOICE_YES) {
                        step->requested_state = FILE_ERASE_RUN;
                        input_lock_set(0);
                        return;
                    }
                    if (choice_get_result() != CHOICE_NO)
                        return;
                    g_menu_work->selected_slot = -1;
                    step->state_work = ERASE_PICK;
                    return;
            }
            return;

        case FILE_ERASE_RUN:
            if (ticks == 0) {
                message_window_open(MSGWIN_ERASING);
                input_lock_set(0);
            }
            switch (step->state_work) {
                case ERASE_RUN_START: {
                    int result;
                    if (message_window_is_shown() == 0)
                        return;
                    result = g_menu_work->callback(g_menu_work->selected_slot + MENU_CMD_ERASE_FILE_A);
                    g_menu_work->selected_slot = -1;
                    switch (result) {
                        case SAVE_OK:
                            file_select_count_stars();
                            step->state_work = ERASE_RUN_DONE;
                            return;
                        case SAVE_FAILED:
                            step->state_work = ERASE_RUN_FAILED;
                            return;
                        case SAVE_CARD_ERROR:
                            OS_Terminate();
                            return;
                    }
                    return;
                }
                case ERASE_RUN_DONE:
                case ERASE_RUN_FAILED:
                    if (message_window_is_open() != 0)
                        return;
                    message_window_open(MSGWIN_ERASE_DONE);
                    step->state_work = ERASE_RUN_WAIT_CLOSE;
                    return;
                case ERASE_RUN_WAIT_CLOSE:
                    if (message_window_is_open() == 0) {
                        step->requested_state = FILE_ACTION_BUTTONS;
                        step->requested_state = FILE_ERASE_PICK;
                    }
                    return;
            }
            return;
    }
}
