#include "Ov007MenuState.h"
#include "Ov007Tween.h"
#include "Ov007Work.h"
#include "Ov007Transition.h"
#include "Ov007Settings.h"
#include "Ov007LayerSlot.h"

#define RECORDS_MSG_EMPTY_FILE        MSGWIN_EMPTY_FILE
#define RECORDS_LAYER_A               LAYER_SLOT_MAIN_TEXT /* the two BG layers the board's sideways scroll moves */
#define RECORDS_LAYER_B               LAYER_SLOT_SUB_TEXT
#define RECORDS_SCROLL_PX_PER_UNIT    8 /* tween 0 counts 8-pixel tiles */
#define RECORDS_SWITCH_EMPTY_PENDING  2 /* stateWork in the switch step: the target file is empty and its message is up */

extern int Tween_Update(void *tween);
extern void InputLock_Clear(int i);
extern void FileSelect_ResetSlotChoice(void);
extern void MessageWindow_Open(int kind);
extern int MessageWindow_IsOpen(void);
extern void InputLock_Set(int i);
extern void RequestScreenFade(int kind, int flags, void (*onEnd)(void));
extern void MenuText_DrawRecordBoard(int slot, void *records, int alt);
extern void BgLayer_Scroll(struct Ov007BgLayer *layer, int x, int y, u16 tile);
extern void MenuText_ScrollRecordBoard(int n);

/* The record-board steps of the file select: pick a file (an empty one says
 * so), draw its record board and slide it in, then wait for another file and
 * slide sideways over to its board, or slide the board out. Tween 0 drives
 * the sideways scroll of BG layers 6 and 7, tween 1 the board's own scroll. */
void FileSelect_UpdateRecordBoard(void) {
    Ov007MenuState *step = gMenuWork->states[STATES_STEP];
    unsigned char *fileUsed = gMenuWork->settings->bootArgs->fileUsed;
    int ticks = step->stateTicks;
    Ov007Tween *tween0 = gMenuWork->tweens[0];
    Ov007Tween *tween1 = gMenuWork->tweens[1];
    int arrived0 = Tween_Update(tween0);
    int arrived1 = Tween_Update(tween1);
    int scrollLayers = (arrived0 == 0);
    int scrollBoard = (arrived1 == 0);
    int st = step->currentState;

    switch (st) {
    case FILE_RECORDS_PICK:
        if (ticks == 0) {
            InputLock_Clear(0);
            FileSelect_ResetSlotChoice();
            gMenuWork->states[STATES_BUTTONS]->requestedState = BUTTONS_RECORDS_PICK;
        }
        switch (step->stateWork) {
        case 0: {
            int selectedSlot = gMenuWork->selectedSlot;
            if (selectedSlot != -1) {
                if (fileUsed[selectedSlot] != 0) {
                    step->requestedState = FILE_RECORDS_SHOW;
                } else {
                    gMenuWork->selectedSlot = -1;
                    MessageWindow_Open(RECORDS_MSG_EMPTY_FILE);
                    step->stateWork = 1;
                }
            }
            break;
        }
        case 1:
            if (MessageWindow_IsOpen() == 0) {
                step->stateWork = 0;
            }
            break;
        }
        break;
    case FILE_RECORDS_SHOW:
        if (ticks == 0) {
            InputLock_Set(0);
            RequestScreenFade(SCREEN_FADE_DIM, SCREEN_FADE_FORWARD | SCREEN_FADE_SUB_ONLY, 0);
            gMenuWork->states[STATES_BUTTONS]->requestedState = BUTTONS_RECORDS;
            MenuText_DrawRecordBoard(gMenuWork->selectedSlot, gMenuWork->settings,
                                     gMenuWork->recordBoardAlt);
            tween0->state = TWEEN_RUNNING;
            tween0->mode = TWEEN_STEP;
            tween0->t = 0;
            tween0->step = 0;
            tween0->from = 0;
            *tween0->out = tween0->from;
            tween0->to = 0;
            tween1->state = TWEEN_RUNNING;
            tween1->mode = TWEEN_STEP;
            tween1->t = 0;
            tween1->step = FX32_CONST(2.0);
            tween1->from = FX32_CONST(48);
            *tween1->out = tween1->from;
            tween1->to = FX32_CONST(1.0);
        } else if (arrived1 != 0) {
            step->requestedState = FILE_RECORDS_WAIT;
        }
        break;
    case FILE_RECORDS_WAIT:
        if (ticks == 0) {
            InputLock_Clear(0);
        }
        {
            int target = gMenuWork->targetSlot;
            if (target != -1) {
                if (target != gMenuWork->selectedSlot) {
                    step->requestedState = FILE_RECORDS_SWITCH;
                }
            }
        }
        break;
    case FILE_RECORDS_SWITCH: {
        int fromX = FX32_CONST(32);
        int target = gMenuWork->targetSlot;
        int toX = -FX32_CONST(32);
        if (target < gMenuWork->selectedSlot) {
            toX = FX32_CONST(32);
            fromX = -FX32_CONST(32);
        }
        if (ticks == 0) {
            InputLock_Set(0);
            tween0->state = TWEEN_RUNNING;
            tween0->mode = TWEEN_STEP;
            tween0->t = 0;
            tween0->step = FX32_CONST(3.0);
            tween0->from = 0;
            *tween0->out = tween0->from;
            tween0->to = toX;
        } else if (arrived0 != 0) {
            switch (step->stateWork) {
            case 1:
                gMenuWork->selectedSlot = target;
                gMenuWork->targetSlot = -1;
                step->requestedState = FILE_RECORDS_WAIT;
                break;
            case 0:
            case RECORDS_SWITCH_EMPTY_PENDING:
                if (fileUsed[target] != 0) {
                    if (MessageWindow_IsOpen() == 0) {
                        InputLock_Set(0);
                        if (step->stateWork == RECORDS_SWITCH_EMPTY_PENDING) {
                            RequestScreenFade(SCREEN_FADE_DIM, SCREEN_FADE_FORWARD | SCREEN_FADE_SUB_ONLY, 0);
                            gMenuWork->states[STATES_BUTTONS]->requestedState = BUTTONS_RECORDS;
                        }
                        MenuText_DrawRecordBoard(gMenuWork->targetSlot, gMenuWork->settings,
                                                 gMenuWork->recordBoardAlt);
                        scrollLayers = 1;
                        tween0->state = TWEEN_RUNNING;
                        tween0->mode = TWEEN_STEP;
                        tween0->t = 0;
                        tween0->step = FX32_CONST(3.0);
                        tween0->from = fromX;
                        *tween0->out = tween0->from;
                        tween0->to = 0;
                        tween1->state = TWEEN_RUNNING;
                        tween1->mode = TWEEN_STEP;
                        tween1->t = 0;
                        tween1->step = FX32_CONST(1.0);
                        tween1->from = FX32_CONST(1.0);
                        *tween1->out = tween1->from;
                        tween1->to = FX32_CONST(1.0);
                        step->stateWork = 1;
                    }
                } else {
                    int t;
                    RequestScreenFade(SCREEN_FADE_DIM, SCREEN_FADE_SUB_ONLY, 0);
                    gMenuWork->states[STATES_BUTTONS]->requestedState = BUTTONS_RECORDS_PICK;
                    t = gMenuWork->selectedSlot;
                    gMenuWork->selectedSlot = gMenuWork->targetSlot;
                    gMenuWork->targetSlot = t;
                    MessageWindow_Open(RECORDS_MSG_EMPTY_FILE);
                    BgLayer_Scroll(gMenuWork->layerSlots[RECORDS_LAYER_A]->layer, 0, 0, 0);
                    step->stateWork = RECORDS_SWITCH_EMPTY_PENDING;
                }
                break;
            }
        }
        break;
    }
    case FILE_RECORDS_HIDE:
        if (ticks == 0) {
            InputLock_Set(0);
            if (step->previousState == FILE_RECORDS_PICK) {
                step->requestedState = FILE_ACTION_BUTTONS;
            } else {
                RequestScreenFade(SCREEN_FADE_DIM, SCREEN_FADE_SUB_ONLY, 0);
                gMenuWork->states[STATES_BUTTONS]->requestedState = BUTTONS_RECORDS_PICK;
                tween1->state = TWEEN_RUNNING;
                tween1->mode = TWEEN_STEP;
                tween1->t = 0;
                tween1->step = FX32_CONST(2.0);
                tween1->from = FX32_CONST(1.0);
                *tween1->out = tween1->from;
                tween1->to = FX32_CONST(48);
            }
        } else if (arrived1 != 0) {
            if (step->previousState == FILE_RECORDS_WAIT) {
                step->requestedState = FILE_RECORDS_PICK;
            } else {
                step->requestedState = FILE_ACTION_BUTTONS;
            }
        }
        break;
    }

    if (step->currentState == FILE_RECORDS_PICK)
        return;
    if (MessageWindow_IsOpen() != 0)
        return;
    if (scrollLayers != 0) {
        BgLayer_Scroll(gMenuWork->layerSlots[RECORDS_LAYER_A]->layer, (gMenuWork->tweenOut[0] >> FX32_SHIFT) * RECORDS_SCROLL_PX_PER_UNIT, 0,
                            0);
        BgLayer_Scroll(gMenuWork->layerSlots[RECORDS_LAYER_B]->layer, (gMenuWork->tweenOut[0] >> FX32_SHIFT) * RECORDS_SCROLL_PX_PER_UNIT, 0,
                            0);
    }
    if (scrollBoard == 0)
        return;
    MenuText_ScrollRecordBoard(gMenuWork->tweenOut[1] >> 12);
}
