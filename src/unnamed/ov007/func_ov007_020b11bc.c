#include "Ov007MenuState.h"
#include "Ov007Work.h"

extern void Title_StartModelAnim(int anim, int startFrame, int fadeFrames);
extern void Title_ResetPanels(void);
extern void Settings_Open(void);

/* On states[1]'s first tick: states[2] to state 0xe, Title_StartModelAnim(2,
 * 0, 8), item 9 as the chosen item and Title_ResetPanels; on its second
 * tick, Settings_Open. */
void Title_UpdateSettings(void) {
    Ov007Work *w = gMenuWork;
    int ticks = w->states[1]->stateTicks;
    if (ticks == 0) {
        w->states[2]->requestedState = 0xe;
        Title_StartModelAnim(2, 0, 8);
        gMenuWork->chosenItemId = 9;
        Title_ResetPanels();
    }
    if (ticks == 1) {
        Settings_Open();
    }
}
