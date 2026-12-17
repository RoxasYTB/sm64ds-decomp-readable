//cpp
#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Item.h"
#include "nitro/fx/fx_cp.h"

extern int PickerScene_IsIdle(void);
extern void PickerShow_PickAnims(int cycle, int cycleTick, int *scaleAnim, int *moveAnim);
extern Ov007MenuState *PickerScene_GetScaleAnimState(void);
extern Ov007MenuState *PickerScene_GetMoveAnimState(void);
extern "C" void PickerScene_Update(void);

typedef char
    Ov007Work_itemNodes_must_be_at_0xa4[(int)&((Ov007Work *)0)->itemNodes == 0xa4 ? 1 : -1];

#define SHOW_INTRO_TICKS 60
#define SHOW_CYCLE_TICKS 240
#define SHOW_WIGGLE_FRAMES 60

/* Updates the picker show screen. After a one-second intro, every four seconds
 * it wiggles item node 1 and lets PickerShow_PickAnims choose the picker's
 * next scale and move animations; while the picker is busy, or during the
 * intro, both animations are set back to 0. */
void PickerShow_Update(void) {
    int resetAnims = 0;
    int showTicks = gMenuWork->states[STATES_STEP]->stateTicks - SHOW_INTRO_TICKS;
    if (showTicks >= 0) {
        int cycleTick = FX_ModS32(showTicks, SHOW_CYCLE_TICKS);
        int cycle = FX_DivS32(showTicks - cycleTick, SHOW_CYCLE_TICKS);
        if (cycleTick == 0) {
            Ov007Item *item = gMenuWork->itemNodes[1]->item;
            item->wiggleFrames = SHOW_WIGGLE_FRAMES;
            item->wiggleTimer = item->wiggleFrames;
        }
        int cameFromDraw = gMenuWork->states[STATES_SCREEN]->previousState == SCREEN_PICKER_DRAW;
        if (PickerScene_IsIdle() != 0 && cycle >= cameFromDraw) {
            int scaleAnim = -1, moveAnim = -1;
            PickerShow_PickAnims(cycle, cycleTick, &scaleAnim, &moveAnim);
            if (scaleAnim != -1)
                PickerScene_GetScaleAnimState()->requestedState = (short)scaleAnim;
            if (moveAnim != -1)
                PickerScene_GetMoveAnimState()->requestedState = (short)moveAnim;
        } else {
            resetAnims = 1;
        }
    } else {
        resetAnims = 1;
    }
    if (resetAnims) {
        PickerScene_GetScaleAnimState()->requestedState = 0;
        PickerScene_GetMoveAnimState()->requestedState = 0;
    }
    PickerScene_Update();
}
