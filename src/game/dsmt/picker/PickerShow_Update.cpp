//cpp
#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Item.h"
#include "nitro/fx/fx_cp.h"

extern int PickerScene_IsIdle(void);
extern void PickerShow_PickAnims(int, int, int *, int *);
extern Ov007MenuState *PickerScene_GetScaleAnimState(void);
extern Ov007MenuState *PickerScene_GetMoveAnimState(void);
extern "C" void PickerScene_Update(void);

typedef char
    Ov007Work_itemNodes_must_be_at_0xa4[(int)&((Ov007Work *)0)->itemNodes == 0xa4 ? 1 : -1];

/* Screen 2 update (picker edit). Every 0xf0 ticks of states[1], from tick 0x3c on, re-arms item node 1's
 * 0x3c-frame wiggle; PickerShow_PickAnims picks the state requests below.
 * PickerScene_GetScaleAnimState and PickerScene_GetMoveAnimState return the picker scene's
 * states[2] and states[3] (sPickerScene's words [3] and [4]); their externs
 * keep the tree's int return, so the results are cast here. */
void PickerShow_Update(void) {
    int r6 = 0;
    int n = gMenuWork->states[STATES_STEP]->stateTicks - 60;
    if (n >= 0) {
        int rem = FX_ModS32(n, 240);
        int quo = FX_DivS32(n - rem, 240);
        if (rem == 0) {
            Ov007Item *item = gMenuWork->itemNodes[1]->item;
            item->wiggleFrames = 60;
            item->wiggleTimer = item->wiggleFrames;
        }
        int r7 = gMenuWork->states[STATES_SCREEN]->previousState == 3;
        if (PickerScene_IsIdle() != 0 && quo >= r7) {
            int a = -1, b = -1;
            PickerShow_PickAnims(quo, rem, &a, &b);
            if (a != -1)
                PickerScene_GetScaleAnimState()->requestedState = (short)a;
            if (b != -1)
                PickerScene_GetMoveAnimState()->requestedState = (short)b;
        } else {
            r6 = 1;
        }
    } else {
        r6 = 1;
    }
    if (r6) {
        PickerScene_GetScaleAnimState()->requestedState = 0;
        PickerScene_GetMoveAnimState()->requestedState = 0;
    }
    PickerScene_Update();
}
