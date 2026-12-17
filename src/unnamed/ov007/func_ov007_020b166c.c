#include "Ov007MenuState.h"
#include "Ov007Work.h"

extern void InputLock_Set(int i);
extern void FigureScene_SetScreenBlend(int n);
extern void RequestScreenFade(int kind, int flags, void (*onEnd)(void));
extern void Title_OnFadedIn(void);

/* On states[1]'s first tick: sets the screen quads' corner colours to their
 * end values and fades to Title_OnFadedIn, with fade 1 / 2 when states[0]
 * came from state 6 and 2 / 3 otherwise. */
void Title_UpdateReturn(void) {
    Ov007Work *w = gMenuWork;
    int fromState6 = (w->states[0]->previousState == 6);
    if (w->states[1]->stateTicks != 0)
        return;
    InputLock_Set(0);
    FigureScene_SetScreenBlend(0x1000);
    if (fromState6)
        RequestScreenFade(1, 2, Title_OnFadedIn);
    else
        RequestScreenFade(2, 3, Title_OnFadedIn);
}
