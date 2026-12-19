#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/file_select/file_select.h"

void file_select_on_leave_faded(void)
{
    g_menu_work->states[STATES_STEP]->requested_state = FILE_CHOICE_READY;
}
