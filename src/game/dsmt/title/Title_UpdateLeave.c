#include "Ov007MenuState.h"
#include "Ov007Work.h"

extern void RequestScreenFade(int kind, int flags, void (*onEnd)(void));
extern void InputLock_Set(int i);
extern void Title_OnLeaveFaded(void);

/* TITLE_LEAVE: on its first frame fades out to Title_OnLeaveFaded and,
 * unless the opening is only being replayed, stops the music. */
void Title_UpdateLeave(void) {
    Ov007Work *work = gMenuWork;
    if (work->states[STATES_STEP]->stateTicks != 0)
        return;
    {
        int choice = work->pendingChoice;
        if (choice == MENU_CHOICE_REPLAY_OPENING) {
            RequestScreenFade(1, 0, Title_OnLeaveFaded);
        } else {
            if (choice == 0xa || choice == 0xb) {
                RequestScreenFade(2, 0, Title_OnLeaveFaded);
            } else {
                RequestScreenFade(1, 0, Title_OnLeaveFaded);
            }
            gMenuWork->callback(MENU_CMD_STOP_MUSIC);
        }
    }
    InputLock_Set(0);
}
