#include "Ov007MenuState.h"
#include "Ov007Work.h"

extern void InputLock_Set(int i);
extern void RequestScreenFade(int kind, int flags, void (*onEnd)(void));
extern void Menu_ReturnToTitle(void);
extern void FileSelect_OnLeaveFaded(void);

/* FILE_LEAVE: locks input, and half a second later fades out (back to the
 * title when nothing was chosen, else to FileSelect_OnLeaveFaded) and stops
 * the music. */
void FileSelect_UpdateLeave(void) {
    Ov007Work *work = gMenuWork;
    if (work->states[STATES_STEP]->stateTicks == 0) {
        InputLock_Set(0);
    }
    work = gMenuWork;
    if (work->states[STATES_STEP]->stateTicks != 30)
        return;
    if (work->pendingChoice == MENU_CHOICE_NONE) {
        RequestScreenFade(2, 1, Menu_ReturnToTitle);
    } else {
        RequestScreenFade(1, 0, FileSelect_OnLeaveFaded);
    }
    gMenuWork->callback(MENU_CMD_STOP_MUSIC);
}
