#include "menu/core/menu_pad.h"
#include "menu/core/menu.h"

void Ov007Pad::ClearFrameCounts() {
    int i;
    for (i = 0; i < PAD_NUM_BUTTONS; i++) {
        releasedFrames[i] = 0;
        heldFrames[i] = releasedFrames[i];
    }
}
