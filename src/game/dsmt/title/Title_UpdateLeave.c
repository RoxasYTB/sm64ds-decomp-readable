#include "Ov007MenuState.h"
#include "Ov007Work.h"

extern void RequestScreenFade(int kind, int flags, void (*onEnd)(void));
extern void InputLock_Set(int i);
extern void Title_OnLeaveFaded(void);

/* On the first tick of states[1]'s state, fades out to Title_OnLeaveFaded:
 * fade 2 for pending choices 0xa and 0xb, fade 1 otherwise. Unless the
 * choice is 8 it also passes 0x13 to the work block's callback. */
void Title_UpdateLeave(void) {
    Ov007Work *w = gMenuWork;
    if (w->states[1]->stateTicks != 0)
        return;
    {
        int choice = w->pendingChoice;
        if (choice == 8) {
            RequestScreenFade(1, 0, Title_OnLeaveFaded);
        } else {
            if (choice == 0xa || choice == 0xb) {
                RequestScreenFade(2, 0, Title_OnLeaveFaded);
            } else {
                RequestScreenFade(1, 0, Title_OnLeaveFaded);
            }
            gMenuWork->callback(0x13);
        }
    }
    InputLock_Set(0);
}
