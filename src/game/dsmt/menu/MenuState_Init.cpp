#include "Ov007MenuState.h"
#include "dsmt/menu.h"

void Ov007MenuState::Init(int initialState) {
    s16 beforeInitialState = (s16)(initialState - 1);
    currentState = (s16)initialState;
    lastTickState = beforeInitialState;
    stateWork = 0;
    previousState = beforeInitialState;
    stateTicks = 0;
    requestedState = -1;
}
