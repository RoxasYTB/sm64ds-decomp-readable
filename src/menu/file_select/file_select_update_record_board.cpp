#include "menu/core/menu_state.h"
#include "menu/util/tween.h"
#include "menu/core/menu_work.h"
#include "menu/core/transition_state.h"
#include "menu/core/settings_screen.h"
#include "menu/gfx2d/layer_slot.h"
#include "menu/file_select/file_select.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/core/menu_input_lock.h"
#include "menu/util/menu_math.h"
#include "menu/core/menu_message_window.h"
#include "menu/core/menu_screen_fade.h"

#define RECORDS_MSG_EMPTY_FILE        MSGWIN_EMPTY_FILE
#define RECORDS_LAYER_A               LAYER_SLOT_MAIN_TEXT
#define RECORDS_LAYER_B               LAYER_SLOT_SUB_TEXT
#define RECORDS_SCROLL_PX_PER_UNIT    8
#define RECORDS_SWITCH_EMPTY_PENDING  2

void file_select_update_record_board(void)
{
    Ov007MenuState* step = g_menu_work->states[STATES_STEP];
    unsigned char* file_used = g_menu_work->settings->boot_args->file_used;
    int ticks = step->state_ticks;
    Ov007Tween* tween0 = g_menu_work->tweens[0];
    Ov007Tween* tween1 = g_menu_work->tweens[1];
    int arrived0 = tween_update(tween0);
    int arrived1 = tween_update(tween1);
    int scroll_layers = (arrived0 == 0);
    int scroll_board = (arrived1 == 0);
    int st = step->current_state;

    switch (st) {
        case FILE_RECORDS_PICK:
            if (ticks == 0) {
                input_lock_clear(0);
                file_select_reset_slot_choice();
                g_menu_work->states[STATES_BUTTONS]->requested_state = BUTTONS_RECORDS_PICK;
            }
            switch (step->state_work) {
                case 0: {
                    int selected_slot = g_menu_work->selected_slot;
                    if (selected_slot != -1) {
                        if (file_used[selected_slot] != 0) {
                            step->requested_state = FILE_RECORDS_SHOW;
                        } else {
                            g_menu_work->selected_slot = -1;
                            message_window_open(RECORDS_MSG_EMPTY_FILE);
                            step->state_work = 1;
                        }
                    }
                    break;
                }
                case 1:
                    if (message_window_is_open() == 0) {
                        step->state_work = 0;
                    }
                    break;
            }
            break;
        case FILE_RECORDS_SHOW:
            if (ticks == 0) {
                input_lock_set(0);
                request_screen_fade(SCREEN_FADE_DIM, SCREEN_FADE_FORWARD | SCREEN_FADE_SUB_ONLY, 0);
                g_menu_work->states[STATES_BUTTONS]->requested_state = BUTTONS_RECORDS;
                menu_text_draw_record_board(
                        g_menu_work->selected_slot, g_menu_work->settings, g_menu_work->record_board_alt
                );
                tween0->state = TWEEN_RUNNING;
                tween0->mode = TWEEN_STEP;
                tween0->t = 0;
                tween0->step = 0;
                tween0->from = 0;
                *tween0->out = tween0->from;
                tween0->to = 0;
                tween1->state = TWEEN_RUNNING;
                tween1->mode = TWEEN_STEP;
                tween1->t = 0;
                tween1->step = FX32_CONST(2.0);
                tween1->from = FX32_CONST(48);
                *tween1->out = tween1->from;
                tween1->to = FX32_CONST(1.0);
            } else if (arrived1 != 0) {
                step->requested_state = FILE_RECORDS_WAIT;
            }
            break;
        case FILE_RECORDS_WAIT:
            if (ticks == 0) {
                input_lock_clear(0);
            }
            {
                int target = g_menu_work->target_slot;
                if (target != -1) {
                    if (target != g_menu_work->selected_slot) {
                        step->requested_state = FILE_RECORDS_SWITCH;
                    }
                }
            }
            break;
        case FILE_RECORDS_SWITCH: {
            int from_x = FX32_CONST(32);
            int target = g_menu_work->target_slot;
            int to_x = -FX32_CONST(32);
            if (target < g_menu_work->selected_slot) {
                to_x = FX32_CONST(32);
                from_x = -FX32_CONST(32);
            }
            if (ticks == 0) {
                input_lock_set(0);
                tween0->state = TWEEN_RUNNING;
                tween0->mode = TWEEN_STEP;
                tween0->t = 0;
                tween0->step = FX32_CONST(3.0);
                tween0->from = 0;
                *tween0->out = tween0->from;
                tween0->to = to_x;
            } else if (arrived0 != 0) {
                switch (step->state_work) {
                    case 1:
                        g_menu_work->selected_slot = target;
                        g_menu_work->target_slot = -1;
                        step->requested_state = FILE_RECORDS_WAIT;
                        break;
                    case 0:
                    case RECORDS_SWITCH_EMPTY_PENDING:
                        if (file_used[target] != 0) {
                            if (message_window_is_open() == 0) {
                                input_lock_set(0);
                                if (step->state_work == RECORDS_SWITCH_EMPTY_PENDING) {
                                    request_screen_fade(
                                            SCREEN_FADE_DIM, SCREEN_FADE_FORWARD | SCREEN_FADE_SUB_ONLY, 0
                                    );
                                    g_menu_work->states[STATES_BUTTONS]->requested_state = BUTTONS_RECORDS;
                                }
                                menu_text_draw_record_board(
                                        g_menu_work->target_slot,
                                        g_menu_work->settings,
                                        g_menu_work->record_board_alt
                                );
                                scroll_layers = 1;
                                tween0->state = TWEEN_RUNNING;
                                tween0->mode = TWEEN_STEP;
                                tween0->t = 0;
                                tween0->step = FX32_CONST(3.0);
                                tween0->from = from_x;
                                *tween0->out = tween0->from;
                                tween0->to = 0;
                                tween1->state = TWEEN_RUNNING;
                                tween1->mode = TWEEN_STEP;
                                tween1->t = 0;
                                tween1->step = FX32_CONST(1.0);
                                tween1->from = FX32_CONST(1.0);
                                *tween1->out = tween1->from;
                                tween1->to = FX32_CONST(1.0);
                                step->state_work = 1;
                            }
                        } else {
                            int t;
                            request_screen_fade(SCREEN_FADE_DIM, SCREEN_FADE_SUB_ONLY, 0);
                            g_menu_work->states[STATES_BUTTONS]->requested_state = BUTTONS_RECORDS_PICK;
                            t = g_menu_work->selected_slot;
                            g_menu_work->selected_slot = g_menu_work->target_slot;
                            g_menu_work->target_slot = t;
                            message_window_open(RECORDS_MSG_EMPTY_FILE);
                            g_menu_work->layer_slots[RECORDS_LAYER_A]->layer->scroll(0, 0, 0);
                            step->state_work = RECORDS_SWITCH_EMPTY_PENDING;
                        }
                        break;
                }
            }
            break;
        }
        case FILE_RECORDS_HIDE:
            if (ticks == 0) {
                input_lock_set(0);
                if (step->previous_state == FILE_RECORDS_PICK) {
                    step->requested_state = FILE_ACTION_BUTTONS;
                } else {
                    request_screen_fade(SCREEN_FADE_DIM, SCREEN_FADE_SUB_ONLY, 0);
                    g_menu_work->states[STATES_BUTTONS]->requested_state = BUTTONS_RECORDS_PICK;
                    tween1->state = TWEEN_RUNNING;
                    tween1->mode = TWEEN_STEP;
                    tween1->t = 0;
                    tween1->step = FX32_CONST(2.0);
                    tween1->from = FX32_CONST(1.0);
                    *tween1->out = tween1->from;
                    tween1->to = FX32_CONST(48);
                }
            } else if (arrived1 != 0) {
                if (step->previous_state == FILE_RECORDS_WAIT) {
                    step->requested_state = FILE_RECORDS_PICK;
                } else {
                    step->requested_state = FILE_ACTION_BUTTONS;
                }
            }
            break;
    }

    if (step->current_state == FILE_RECORDS_PICK)
        return;
    if (message_window_is_open() != 0)
        return;
    if (scroll_layers != 0) {
        g_menu_work->layer_slots[RECORDS_LAYER_A]->layer->scroll(
                (g_menu_work->tween_out[0] >> FX32_SHIFT) * RECORDS_SCROLL_PX_PER_UNIT, 0, 0
        );
        g_menu_work->layer_slots[RECORDS_LAYER_B]->layer->scroll(
                (g_menu_work->tween_out[0] >> FX32_SHIFT) * RECORDS_SCROLL_PX_PER_UNIT, 0, 0
        );
    }
    if (scroll_board == 0)
        return;
    menu_text_scroll_record_board(g_menu_work->tween_out[1] >> 12);
}
