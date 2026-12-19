#include "menu/core/menu_state.h"
#include "menu/core/menu_memory.h"
#include "menu/core/menu.h"

Ov007MenuState *Ov007MenuState::Create(int initialState) {
    Ov007MenuState *state = (Ov007MenuState *)MenuMem_Alloc(0, sizeof(Ov007MenuState));
    state->Init(initialState);
    return state;
}
