#include "Ov007MenuState.h"
#include "Ov007Touch.h"
#include "Ov007Work.h"
#include "Ov007Settings.h"
#include "Ov007Pad.h"
#include "nitro/os/system.h"

extern int data_ov007_020ccc20[];

extern void InputLock_Clear(int i);
extern void FileSelect_ResetSlotChoice(void);
extern void MessageWindow_Open(int kind);
extern void Choice_Open(int kind);
extern int MessageWindow_IsOpen(void);
extern int Choice_GetResult(void);
extern void InputLock_Set(int i);
extern int MessageWindow_IsShown(void);
extern void FileSelect_CountStars(void);
extern int MenuSound_Play(int idx);
extern void MessageWindow_Close(void);

/* states[1]'s copy states (MenuFlow_UpdateFileSelect): 7 picks a used source
 * file, then a target (a used one asks to overwrite, message 9); 8 copies
 * through the owner's command data_ov007_020ccc20[source][target], re-sums the
 * stars and shows the outcome until a press, then goes back to 7. */
void FileSelect_UpdateCopy(void)
{
    Ov007Work *b = gMenuWork;
    Ov007MenuState *s2 = b->states[1];
    int state = s2->currentState;
    int r2var = s2->stateTicks;
    unsigned char *base = b->settings->bootArgs->fileUsed;

    switch (state) {
    case 7:
        if (r2var == 0) {
            InputLock_Clear(0);
            FileSelect_ResetSlotChoice();
            gMenuWork->states[2]->requestedState = 0xc;
        }
        switch (s2->stateWork) {
        case 0: {
            int idx = gMenuWork->selectedSlot;
            if (idx == -1)
                return;
            if (base[idx] != 0) {
                s2->stateWork = 1;
                return;
            }
            MessageWindow_Open(3);
            gMenuWork->selectedSlot = -1;
            s2->stateWork = 2;
            return;
        }
        case 1: {
            int idx = gMenuWork->selectedSlot;
            if (idx == -1) {
                s2->stateWork = 0;
                InputLock_Clear(0);
                return;
            }
            {
                int idx2 = gMenuWork->targetSlot;
                if (idx2 == -1)
                    return;
                if (base[idx2] == 0) {
                    s2->requestedState = 8;
                    return;
                }
                Choice_Open(9);
                s2->stateWork = 3;
                return;
            }
        }
        case 2:
            if (MessageWindow_IsOpen() == 0)
                s2->stateWork = 0;
            return;
        case 3:
            if (Choice_GetResult() == 2) {
                s2->requestedState = 8;
                InputLock_Set(0);
                return;
            }
            if (Choice_GetResult() != 3)
                return;
            gMenuWork->targetSlot = -1;
            s2->stateWork = 0;
            return;
        }
        break;

    case 8:
        if (r2var == 0) {
            InputLock_Set(0);
            MessageWindow_Open(4);
        }
        switch (s2->stateWork) {
        case 0: {
            int r;
            if (MessageWindow_IsShown() == 0)
                return;
            r = gMenuWork->callback(
                ((int(*)[3])data_ov007_020ccc20)[gMenuWork->selectedSlot][gMenuWork->targetSlot]);
            FileSelect_CountStars();
            switch (r) {
            case 0:
                s2->stateWork = 1;
                return;
            case 1:
                s2->stateWork = 2;
                return;
            case 2:
                OS_Terminate();
                return;
            }
            return;
        }
        case 1:
        case 2: {
            int bb;
            if (MessageWindow_IsOpen() != 0)
                return;
            bb = (s2->stateWork == 1);
            MessageWindow_Open(bb ? 5 : gMenuWork->targetSlot + 6);
            gMenuWork->targetSlot = -1;
            gMenuWork->selectedSlot = gMenuWork->targetSlot;
            s2->stateWork = bb ? 4 : 3;
            return;
        }
        case 3:
            if (MessageWindow_IsShown() == 0)
                return;
            {
                Ov007Pad *p54 = gMenuWork->pad;
                unsigned short aa = p54->prevKeys;
                unsigned short bx = p54->keys;
                if ((bx & ~aa) == 0) {
                    Ov007Touch *p50 = gMenuWork->touch;
                    if (p50->cur.touch == 0)
                        return;
                    if (p50->prev.touch != 0)
                        return;
                    if (p50->releasedFrames < 1)
                        return;
                }
                MenuSound_Play(0xc);
                MessageWindow_Close();
                s2->stateWork = 4;
                return;
            }
        case 4:
            if (MessageWindow_IsOpen() == 0)
                s2->requestedState = 7;
            return;
        }
        break;
    }
}
