#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/file_select/file_select.h"
#include "menu/gfx3d/mesh_stage.h"

void FileSelect_Update(void)
{
    Ov007Work *work = gMenuWork;
    short step = work->states[STATES_STEP]->currentState;

    switch (step) {
    case FILE_ACTION_BUTTONS:
        FileSelect_ShowActionButtons();
        break;
    case FILE_SLOTS:
        FileSelect_ShowFileSlots();
        break;
    case FILE_RECORDS_WAIT:
    case FILE_RECORDS_PICK:
    case FILE_RECORDS_SHOW:
    case FILE_RECORDS_SWITCH:
    case FILE_RECORDS_HIDE:
        FileSelect_UpdateRecordBoard();
        break;
    case FILE_COPY_PICK:
    case FILE_COPY_RUN:
        FileSelect_UpdateCopy();
        break;
    case FILE_ERASE_PICK:
    case FILE_ERASE_RUN:
        FileSelect_UpdateErase();
        break;
    case FILE_LEAVE:
        FileSelect_UpdateLeave();
        break;
    case FILE_CHOICE_READY:
        work->choiceReady = 1;
        break;
    }
    MeshScene_Update();
}
