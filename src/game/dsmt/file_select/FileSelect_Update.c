#include "Ov007MenuState.h"
#include "Ov007Work.h"

extern void FileSelect_ShowActionButtons(void);
extern void FileSelect_ShowFileSlots(void);
extern void FileSelect_UpdateRecordBoard(void);
extern void FileSelect_UpdateCopy(void);
extern void FileSelect_UpdateErase(void);
extern void FileSelect_UpdateLeave(void);
extern void MeshScene_Update(void);

/* The file select's update: runs the handler of its current step
 * (FILE_CHOICE_READY just hands the choice back), then steps the 3D mesh
 * background (MeshScene_Update). */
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
