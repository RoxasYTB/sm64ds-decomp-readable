#include "menu/core/menu_state.h"
#include "menu/core/menu.h"

void menu_state_update(Ov007MenuState *state) {
    s16 pending = state->requested_state;

    if (pending != STATE_NONE) {
        s16 current = state->current_state;

        if (pending != current) {
            state->last_tick_state = current;
            state->current_state = state->requested_state;
        }
        state->requested_state = STATE_NONE;
    }

    if (state->current_state != state->last_tick_state) {
        state->state_ticks = 0;
        state->previous_state = state->last_tick_state;
        state->state_work = 0;
    } else if (state->state_ticks < STATE_TICKS_MAX) {
        ++state->state_ticks;
    }

    state->last_tick_state = state->current_state;
}
