#include "menu/core/menu_pad.h"
#include "menu/core/menu_memory.h"
#include "menu/core/menu.h"

Ov007Pad *Ov007Pad::Create(void) {
    Ov007Pad *pad = (Ov007Pad *)MenuMem_Alloc(gPadHeapName, sizeof(Ov007Pad));
    pad->Clear();
    return pad;
}

#pragma long_calls on
void Pad_Free(void *block) {
    MenuMem_Free(block);
}
#pragma long_calls off

void Ov007Pad::Clear() {
    int i;
    prevKeys = 0;
    keys = prevKeys;
    prevDirX = 0;
    dirX = prevDirX;
    prevDirY = 0;
    dirY = prevDirY;
    prevShoulder = 0;
    shoulder = prevShoulder;
    for (i = 0; i < PAD_NUM_BUTTONS; i++) {
        heldFrames[i] = 0;
        releasedFrames[i] = 0;
    }
    inputLock = 0;
}
