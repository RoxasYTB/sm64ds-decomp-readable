#include "Ov007MenuState.h"
#include "Ov007Touch.h"
#include "Ov007Work.h"
#include "menu_sound_ids.h"
#include "Ov007Settings.h"
#include "Ov007Pad.h"
#include "nitro/os/system.h"

extern int sCopyTargetItemIds[];

extern void InputLock_Clear(int i);
extern void FileSelect_ResetSlotChoice(void);
extern void MessageWindow_Open(int kind);
extern void Choice_Open(int kind);
extern int MessageWindow_IsOpen(void);
extern int Choice_GetResult(void);
extern void InputLock_Set(int i);
extern int MessageWindow_IsShown(void);
extern void FileSelect_CountStars(void);
extern int MenuSound_Play(int source);
extern void MessageWindow_Close(void);

/* The copy steps of the file select. FILE_COPY_PICK takes a used source
 * file, then a target (a used target asks before it is overwritten);
 * FILE_COPY_RUN sends the copy command for that pair, re-counts the stars
 * and shows the outcome (a failure waits for a press), then picks again. */
enum CopyPhase { /* stateWork */
    COPY_PICK_SOURCE = 0,
    COPY_PICK_TARGET = 1,
    COPY_EMPTY_NOTICE = 2,     /* the picked source is empty */
    COPY_CONFIRM_OVERWRITE = 3 /* the picked target is in use */
};

enum CopyRunPhase { /* stateWork */
    COPY_RUN_START = 0,
    COPY_RUN_DONE = 1,
    COPY_RUN_FAILED = 2,
    COPY_RUN_WAIT_PRESS = 3,
    COPY_RUN_WAIT_CLOSE = 4
};

void FileSelect_UpdateCopy(void)
{
    Ov007Work *work = gMenuWork;
    Ov007MenuState *step = work->states[STATES_STEP];
    int stepId = step->currentState;
    int ticks = step->stateTicks;
    unsigned char *fileUsed = work->settings->bootArgs->fileUsed;

    switch (stepId) {
    case FILE_COPY_PICK:
        if (ticks == 0) {
            InputLock_Clear(0);
            FileSelect_ResetSlotChoice();
            gMenuWork->states[STATES_BUTTONS]->requestedState = BUTTONS_COPY;
        }
        switch (step->stateWork) {
        case COPY_PICK_SOURCE: {
            int source = gMenuWork->selectedSlot;
            if (source == -1)
                return;
            if (fileUsed[source] != 0) {
                step->stateWork = COPY_PICK_TARGET;
                return;
            }
            MessageWindow_Open(MSGWIN_EMPTY_FILE);
            gMenuWork->selectedSlot = -1;
            step->stateWork = COPY_EMPTY_NOTICE;
            return;
        }
        case COPY_PICK_TARGET: {
            int source = gMenuWork->selectedSlot;
            if (source == -1) {
                step->stateWork = COPY_PICK_SOURCE;
                InputLock_Clear(0);
                return;
            }
            {
                int target = gMenuWork->targetSlot;
                if (target == -1)
                    return;
                if (fileUsed[target] == 0) {
                    step->requestedState = FILE_COPY_RUN;
                    return;
                }
                Choice_Open(MSGWIN_COPY_CONFIRM);
                step->stateWork = COPY_CONFIRM_OVERWRITE;
                return;
            }
        }
        case COPY_EMPTY_NOTICE:
            if (MessageWindow_IsOpen() == 0)
                step->stateWork = COPY_PICK_SOURCE;
            return;
        case COPY_CONFIRM_OVERWRITE:
            if (Choice_GetResult() == CHOICE_YES) {
                step->requestedState = FILE_COPY_RUN;
                InputLock_Set(0);
                return;
            }
            if (Choice_GetResult() != CHOICE_NO)
                return;
            gMenuWork->targetSlot = -1;
            step->stateWork = COPY_PICK_SOURCE;
            return;
        }
        break;

    case FILE_COPY_RUN:
        if (ticks == 0) {
            InputLock_Set(0);
            MessageWindow_Open(MSGWIN_COPYING);
        }
        switch (step->stateWork) {
        case COPY_RUN_START: {
            int result;
            if (MessageWindow_IsShown() == 0)
                return;
            result = gMenuWork->callback(
                ((int(*)[3])sCopyTargetItemIds)[gMenuWork->selectedSlot][gMenuWork->targetSlot]);
            FileSelect_CountStars();
            switch (result) {
            case SAVE_OK:
                step->stateWork = COPY_RUN_DONE;
                return;
            case SAVE_FAILED:
                step->stateWork = COPY_RUN_FAILED;
                return;
            case SAVE_CARD_ERROR:
                OS_Terminate();
                return;
            }
            return;
        }
        case COPY_RUN_DONE:
        case COPY_RUN_FAILED: {
            int copied;
            if (MessageWindow_IsOpen() != 0)
                return;
            copied = (step->stateWork == COPY_RUN_DONE);
            MessageWindow_Open(copied ? MSGWIN_COPY_DONE : gMenuWork->targetSlot + MSGWIN_COPY_FAILED_FILE_A);
            gMenuWork->targetSlot = -1;
            gMenuWork->selectedSlot = gMenuWork->targetSlot;
            step->stateWork = copied ? COPY_RUN_WAIT_CLOSE : COPY_RUN_WAIT_PRESS;
            return;
        }
        case COPY_RUN_WAIT_PRESS:
            if (MessageWindow_IsShown() == 0)
                return;
            {
                Ov007Pad *pad = gMenuWork->pad;
                unsigned short prevKeys = pad->prevKeys;
                unsigned short keys = pad->keys;
                if ((keys & ~prevKeys) == 0) {
                    Ov007Touch *touch = gMenuWork->touch;
                    if (touch->cur.touch == 0)
                        return;
                    if (touch->prev.touch != 0)
                        return;
                    if (touch->releasedFrames < 1)
                        return;
                }
                MenuSound_Play(MENU_SOUND_COPY_CANCEL);
                MessageWindow_Close();
                step->stateWork = COPY_RUN_WAIT_CLOSE;
                return;
            }
        case COPY_RUN_WAIT_CLOSE:
            if (MessageWindow_IsOpen() == 0)
                step->requestedState = FILE_COPY_PICK;
            return;
        }
        break;
    }
}
