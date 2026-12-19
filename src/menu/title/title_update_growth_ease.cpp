#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/title/title_screen.h"

int title_update_growth_ease(void)
{
    Ov007Work* work = g_menu_work;
    return title_get_growth_ease(work->states[STATES_STEP]->state_ticks, &work->model_growth);
}
