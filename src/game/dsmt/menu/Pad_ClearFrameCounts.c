#include "Ov007Pad.h"

/* Zeroes every button's held and released frame counts, leaving keys, the
 * axes and inputLock as they are (Pad_Clear clears those too). */
void Pad_ClearFrameCounts(Ov007Pad *pad) {
    int i;
    for (i = 0; i < PAD_NUM_BUTTONS; i++) {
        pad->releasedFrames[i] = 0;
        pad->heldFrames[i] = pad->releasedFrames[i];
    }
}
