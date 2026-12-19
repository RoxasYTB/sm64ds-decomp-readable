#include "Ov007Pad.h"

void Pad_ClearFrameCounts(Ov007Pad *pad) {
    int i;
    for (i = 0; i < PAD_NUM_BUTTONS; i++) {
        pad->releasedFrames[i] = 0;
        pad->heldFrames[i] = pad->releasedFrames[i];
    }
}
