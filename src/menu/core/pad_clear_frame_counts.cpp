#include "menu/core/menu_pad.h"
#include "menu/core/menu.h"

void Ov007Pad::clear_frame_counts()
{
    int i;
    for (i = 0; i < PAD_NUM_BUTTONS; i++) {
        released_frames[i] = 0;
        held_frames[i] = released_frames[i];
    }
}
