/* Clear the four per-player key records (gPadData, held and pressed,
   as UpdatePadData fills them). The soft reset (UpdateSoftReset in
   SoftReset.cpp) runs it every frame while a reset is pending. */
#include "private/controller_input.h"

#define PAD_PLAYERS 4 /* gPadData has one record per player */

extern PadData gPadData[];

void ClearPadData(void)
{
    PadData *p = gPadData;
    int i;
    for (i = 0; i < PAD_PLAYERS; i++) {
        p->held = 0;
        p->pressed = 0;
        p++;
    }
}
