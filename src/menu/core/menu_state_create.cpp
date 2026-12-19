#include "menu/core/menu_state.h"
#include "menu/core/menu_memory.h"
#include "menu/core/menu.h"

Ov007MenuState *Ov007MenuState::create(int initial_state) {
    Ov007MenuState *state = (Ov007MenuState *)menu_mem_alloc(0, sizeof(Ov007MenuState));
    state->Init(initial_state);
    return state;
}
