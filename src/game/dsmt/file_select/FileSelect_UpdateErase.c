#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Settings.h"
#include "nitro/os/system.h"

extern void InputLock_Clear(int i);
extern void FileSelect_ResetSlotChoice(void);
extern void MessageWindow_Open(int kind);
extern void Choice_Open(int kind);
extern int MessageWindow_IsOpen(void);
extern int Choice_GetResult(void);
extern void InputLock_Set(int i);
extern int MessageWindow_IsShown(void);
extern void FileSelect_CountStars(void);

/* The erase steps of the file select. FILE_ERASE_PICK waits for a slot
 * (an empty one says so, a used one asks yes/no); FILE_ERASE_RUN erases it,
 * re-counts the stars and shows the outcome, then picks again. */
enum ErasePhase { /* stateWork */
    ERASE_PICK = 0,
    ERASE_EMPTY_NOTICE = 1,
    ERASE_CONFIRM = 2
};

enum EraseRunPhase { /* stateWork */
    ERASE_RUN_START = 0,
    ERASE_RUN_DONE = 1,
    ERASE_RUN_FAILED = 2,
    ERASE_RUN_WAIT_CLOSE = 3
};

void FileSelect_UpdateErase(void) {
    Ov007Work *work = gMenuWork;
    Ov007MenuState *step = work->states[STATES_STEP];
    int stepId = step->currentState;
    int ticks = step->stateTicks;
    unsigned char *fileUsed = work->settings->bootArgs->fileUsed;

    switch (stepId) {
    case FILE_ERASE_PICK:
        if (ticks == 0) {
            InputLock_Clear(0);
            FileSelect_ResetSlotChoice();
            gMenuWork->states[STATES_BUTTONS]->requestedState = BUTTONS_ERASE;
        }
        switch (step->stateWork) {
        case ERASE_PICK: {
            int slot = gMenuWork->selectedSlot;
            if (slot == -1)
                return;
            if (fileUsed[slot] == 0) {
                MessageWindow_Open(MSGWIN_EMPTY_FILE);
                gMenuWork->selectedSlot = -1;
                step->stateWork = ERASE_EMPTY_NOTICE;
            } else {
                Choice_Open(MSGWIN_ERASE_CONFIRM);
                step->stateWork = ERASE_CONFIRM;
            }
            return;
        }
        case ERASE_EMPTY_NOTICE:
            if (MessageWindow_IsOpen() == 0)
                step->stateWork = ERASE_PICK;
            return;
        case ERASE_CONFIRM:
            if (Choice_GetResult() == CHOICE_YES) {
                step->requestedState = FILE_ERASE_RUN;
                InputLock_Set(0);
                return;
            }
            if (Choice_GetResult() != CHOICE_NO)
                return;
            gMenuWork->selectedSlot = -1;
            step->stateWork = ERASE_PICK;
            return;
        }
        return;

    case FILE_ERASE_RUN:
        if (ticks == 0) {
            MessageWindow_Open(MSGWIN_ERASING);
            InputLock_Set(0);
        }
        switch (step->stateWork) {
        case ERASE_RUN_START: {
            int result;
            if (MessageWindow_IsShown() == 0)
                return;
            result = gMenuWork->callback(gMenuWork->selectedSlot + MENU_CMD_ERASE_FILE_A);
            gMenuWork->selectedSlot = -1;
            switch (result) {
            case SAVE_OK:
                FileSelect_CountStars();
                step->stateWork = ERASE_RUN_DONE;
                return;
            case SAVE_FAILED:
                step->stateWork = ERASE_RUN_FAILED;
                return;
            case SAVE_CARD_ERROR:
                OS_Terminate();
                return;
            }
            return;
        }
        case ERASE_RUN_DONE:
        case ERASE_RUN_FAILED:
            if (MessageWindow_IsOpen() != 0)
                return;
            MessageWindow_Open(MSGWIN_ERASE_DONE);
            step->stateWork = ERASE_RUN_WAIT_CLOSE;
            return;
        case ERASE_RUN_WAIT_CLOSE:
            if (MessageWindow_IsOpen() == 0) {
                step->requestedState = FILE_ACTION_BUTTONS; /* overwritten at once */
                step->requestedState = FILE_ERASE_PICK;
            }
            return;
        }
        return;
    }
}
