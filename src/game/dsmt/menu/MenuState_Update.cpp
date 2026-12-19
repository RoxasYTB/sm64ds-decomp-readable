#include "Ov007MenuState.h"
#include "dsmt/menu.h"

void MenuState_Update(Ov007MenuState *state) {
    s16 pending = state->requestedState;

    if (pending != STATE_NONE) {
        s16 current = state->currentState;

        if (pending != current) {
            state->lastTickState = current;
            state->currentState = state->requestedState;
        }
        state->requestedState = STATE_NONE;
    }

    if (state->currentState != state->lastTickState) {
        state->stateTicks = 0;
        state->previousState = state->lastTickState;
        state->stateWork = 0;
    } else if (state->stateTicks < STATE_TICKS_MAX) {
        ++state->stateTicks;
    }

    state->lastTickState = state->currentState;
}
