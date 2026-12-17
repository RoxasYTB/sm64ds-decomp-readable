//cpp
#include "nitro/fx/fx_cp.h"

extern "C" int Math_Random(int range);
/* PickerShow_Update's idle show: on the first tick of each cycle, picks the
 * picker's scale and move animations from the cycle number modulo 8, some at
 * random; one time in four the move is dropped (0). */
void PickerShow_PickAnims(int cycle, int cycleTick, int *scaleAnim, int *moveAnim) {
    int tick = cycleTick;
    int step = FX_ModS32(cycle, 8);
    if (tick != 0)
        return;
    switch (step) {
    case 0:
    case 4:
        *scaleAnim = 1;
        *moveAnim = Math_Random(2) ? 1 : 2;
        break;
    case 2:
    case 6:
        *scaleAnim = 1;
        *moveAnim = Math_Random(2) ? 4 : 3;
        break;
    case 1:
        *scaleAnim = 3;
        *moveAnim = 0;
        break;
    case 5:
        *scaleAnim = 2;
        *moveAnim = 6;
        break;
    case 3:
    case 7:
        *moveAnim = 0;
        *scaleAnim = 4;
        break;
    }
    if (Math_Random(4) == 0)
        *moveAnim = 0;
}
