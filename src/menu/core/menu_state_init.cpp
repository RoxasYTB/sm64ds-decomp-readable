#include "menu/core/menu_state.h"
#include "menu/core/menu.h"

void Ov007MenuState::Init(int initial_state)
{
    s16 before_initial_state = (s16)(initial_state - 1);
    current_state = (s16)initial_state;
    last_tick_state = before_initial_state;
    state_work = 0;
    previous_state = before_initial_state;
    state_ticks = 0;
    requested_state = -1;
}
