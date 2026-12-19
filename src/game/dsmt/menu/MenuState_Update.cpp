//cpp
#include "Ov007MenuState.h"

extern "C" {

/* Consume a pending request, detect entry (including direct state changes),
 * then advance the saturating state timer. Requesting the current state does
 * not restart it. The previous entered state survives subsequent ticks. */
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
}
