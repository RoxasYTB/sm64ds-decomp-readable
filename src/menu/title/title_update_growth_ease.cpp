#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/title/title_screen.h"

int Title_UpdateGrowthEase(void) {
    Ov007Work *work = gMenuWork;
    return Title_GetGrowthEase(work->states[STATES_STEP]->stateTicks, &work->modelGrowth);
}
