#include "Ov007MenuState.h"
#include "Ov007Work.h"

extern void FileSelect_ShowActionButtons(void);
extern void FileSelect_ShowFileSlots(void);
extern void FileSelect_UpdateRecordBoard(void);
extern void FileSelect_UpdateCopy(void);
extern void FileSelect_UpdateErase(void);
extern void FileSelect_UpdateLeave(void);
extern void MeshScene_Update(void);

/* Screen 5 (file select) update: runs the handler for states[1]'s current
 * state; state 12 just marks the choice ready. Then MeshScene_Update. */
void FileSelect_Update(void)
{
    Ov007Work *w = gMenuWork;
    short state = w->states[1]->currentState;

    switch (state) {
    case 0:
        FileSelect_ShowActionButtons();
        break;
    case 1:
        FileSelect_ShowFileSlots();
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        FileSelect_UpdateRecordBoard();
        break;
    case 7:
    case 8:
        FileSelect_UpdateCopy();
        break;
    case 9:
    case 10:
        FileSelect_UpdateErase();
        break;
    case 11:
        FileSelect_UpdateLeave();
        break;
    case 12:
        w->choiceReady = 1;
        break;
    }
    MeshScene_Update();
}
