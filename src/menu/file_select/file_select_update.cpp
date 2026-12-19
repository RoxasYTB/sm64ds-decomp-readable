#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/file_select/file_select.h"
#include "menu/gfx3d/mesh_stage.h"

void file_select_update(void)
{
    Ov007Work* work = g_menu_work;
    short step = work->states[STATES_STEP]->current_state;

    switch (step) {
        case FILE_ACTION_BUTTONS:
            file_select_show_action_buttons();
            break;
        case FILE_SLOTS:
            file_select_show_file_slots();
            break;
        case FILE_RECORDS_WAIT:
        case FILE_RECORDS_PICK:
        case FILE_RECORDS_SHOW:
        case FILE_RECORDS_SWITCH:
        case FILE_RECORDS_HIDE:
            file_select_update_record_board();
            break;
        case FILE_COPY_PICK:
        case FILE_COPY_RUN:
            file_select_update_copy();
            break;
        case FILE_ERASE_PICK:
        case FILE_ERASE_RUN:
            file_select_update_erase();
            break;
        case FILE_LEAVE:
            file_select_update_leave();
            break;
        case FILE_CHOICE_READY:
            work->choice_ready = 1;
            break;
    }
    mesh_scene_update();
}
