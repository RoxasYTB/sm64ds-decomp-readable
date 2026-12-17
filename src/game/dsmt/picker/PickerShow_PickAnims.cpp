//cpp
#include "nitro/fx/fx_cp.h"

extern "C" int Math_Random(int r4);
/* MenuFlow_UpdatePickerEdit's idle show: at phase 0 of cycle r0, picks the
 * picker's scale (*r5) and move (*r4) animations by r0 % 8, some at random;
 * one time in four the move is dropped (0). */
void PickerShow_PickAnims(int r0, int r1, int *r5, int *r4) {
    int r6 = r1;
    int x = FX_ModS32(r0, 8);
    if (r6 != 0)
        return;
    switch (x) {
    case 0:
    case 4:
        *r5 = 1;
        *r4 = Math_Random(2) ? 1 : 2;
        break;
    case 2:
    case 6:
        *r5 = 1;
        *r4 = Math_Random(2) ? 4 : 3;
        break;
    case 1:
        *r5 = 3;
        *r4 = 0;
        break;
    case 5:
        *r5 = 2;
        *r4 = 6;
        break;
    case 3:
    case 7:
        *r4 = 0;
        *r5 = 4;
        break;
    }
    if (Math_Random(4) == 0)
        *r4 = 0;
}
