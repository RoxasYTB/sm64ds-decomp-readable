#include "private/controller_input.h"

#define PAD_PLAYERS 4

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
