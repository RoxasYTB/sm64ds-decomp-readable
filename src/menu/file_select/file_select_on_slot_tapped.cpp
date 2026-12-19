#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/file_select/file_select.h"
#include "menu/core/menu.h"

void file_select_on_slot_tapped(int slot)
{
    Ov007Work* work = g_menu_work;
    switch (work->states[STATES_STEP]->current_state) {
        case FILE_ACTION_BUTTONS:
            menu_choose(slot + MENU_CHOICE_FILE_A);
            break;
        case FILE_RECORDS_PICK:
            work->selected_slot = slot;
            break;
        case FILE_RECORDS_WAIT:
            work->target_slot = slot;
            break;
        case FILE_COPY_PICK: {
            int source = work->selected_slot;
            if (source == -1) {
                work->selected_slot = slot;
                return;
            }
            if (slot == source)
                work->selected_slot = -1;
            else
                work->target_slot = slot;
        } break;
        case FILE_ERASE_PICK:
            if (work->selected_slot == -1)
                work->selected_slot = slot;
            break;
    }
}
