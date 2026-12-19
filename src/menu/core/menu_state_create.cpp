#include "menu/core/menu_state.h"
#include "menu/core/menu_memory.h"
#include "menu/core/menu.h"

MenuMenuState* MenuMenuState::create(int initial_state)
{
    MenuMenuState* state = (MenuMenuState*)menu_mem_alloc(0, sizeof(MenuMenuState));
    state->init(initial_state);
    return state;
}
