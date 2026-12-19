#include "Ov007MenuState.h"

void MenuState_Init(Ov007MenuState *state, int initialState) {
    s16 beforeInitialState = (s16)(initialState - 1);
    state->currentState = (s16)initialState;
    state->lastTickState = beforeInitialState;
    state->stateWork = 0;
    state->previousState = beforeInitialState;
    state->stateTicks = 0;
    state->requestedState = -1;
}
