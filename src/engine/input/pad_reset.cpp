#include "engine/input/input_devices.h"

void clear_pad_data(void)
{
    PadSample* p = g_pad_data;
    int i;
    for (i = 0; i < PAD_PLAYERS; i++) {
        p->held = 0;
        p->pressed = 0;
        p++;
    }
}
