#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Transition.h"

#define FILE_LEAVE_FADE_DELAY_FRAMES 30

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
    if (work->states[STATES_STEP]->stateTicks != FILE_LEAVE_FADE_DELAY_FRAMES)
        return;
    if (work->pendingChoice == MENU_CHOICE_NONE) {
        RequestScreenFade(SCREEN_FADE_FROM_BLACK, SCREEN_FADE_MODEL, Menu_ReturnToTitle);
    } else {
        RequestScreenFade(SCREEN_FADE_FROM_WHITE, 0, FileSelect_OnLeaveFaded);
    }
    gMenuWork->callback(MENU_CMD_STOP_MUSIC);
}
