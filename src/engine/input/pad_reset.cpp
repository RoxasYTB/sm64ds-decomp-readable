#include "engine/input/input_devices.h"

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
