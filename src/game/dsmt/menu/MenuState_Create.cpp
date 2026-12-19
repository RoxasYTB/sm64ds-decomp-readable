#include "Ov007MenuState.h"
#include "Ov007MenuMem.h"
#include "dsmt/menu.h"

Ov007MenuState *Ov007MenuState::Create(int initialState) {
    Ov007MenuState *state = (Ov007MenuState *)MenuMem_Alloc(0, sizeof(Ov007MenuState));
    state->Init(initialState);
    return state;
}
