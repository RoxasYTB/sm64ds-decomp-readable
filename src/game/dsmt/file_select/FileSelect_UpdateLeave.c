#include "Ov007MenuState.h"
#include "Ov007Work.h"

extern void InputLock_Set(int i);
extern void RequestScreenFade(int kind, int flags, void (*onEnd)(void));
extern void Menu_ReturnToTitle(void);
extern void FileSelect_OnLeaveFaded(void);

/* On entering states[1]'s current state it calls InputLock_Set(0);
 * 0x1e ticks in, it fades out to Menu_ReturnToTitle (no choice pending)
 * or FileSelect_OnLeaveFaded, and passes 0x13 to the manager's callback. */
void FileSelect_UpdateLeave(void) {
    Ov007Work *g = gMenuWork;
    if (g->states[1]->stateTicks == 0) {
        InputLock_Set(0);
    }
    g = gMenuWork;
    if (g->states[1]->stateTicks != 30)
        return;
    if (g->pendingChoice == 0) {
        RequestScreenFade(2, 1, Menu_ReturnToTitle);
    } else {
        RequestScreenFade(1, 0, FileSelect_OnLeaveFaded);
    }
    gMenuWork->callback(0x13);
}
