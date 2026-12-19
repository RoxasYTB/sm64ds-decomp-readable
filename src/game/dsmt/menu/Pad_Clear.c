#include "Ov007Pad.h"
#include "Ov007MenuMem.h"

extern char gPadHeapName[]; /* "pad" */
extern void Pad_Clear(Ov007Pad *pad);

/* Allocates the pad record Ov007Work::pad points at and clears it. */
Ov007Pad *Pad_Create(void) {
    Ov007Pad *pad = MenuMem_Alloc(gPadHeapName, sizeof(Ov007Pad));
    Pad_Clear(pad);
    return pad;
}

/* Frees the pad record. Long-branch veneer: long_calls emits the pooled `ldr ip,[pc]; bx ip`
 * absolute tail-call; bracketed because the pragma is positional. */
#pragma long_calls on
void Pad_Free(void *block) {
    MenuMem_Free(block);
}
#pragma long_calls off

/* Clears the pad: keys, the three axes, every frame count and inputLock. */
void Pad_Clear(Ov007Pad *pad) {
    int i;
    pad->prevKeys = 0;
    pad->keys = pad->prevKeys;
    pad->prevDirX = 0;
    pad->dirX = pad->prevDirX;
    pad->prevDirY = 0;
    pad->dirY = pad->prevDirY;
    pad->prevShoulder = 0;
    pad->shoulder = pad->prevShoulder;
    for (i = 0; i < PAD_NUM_BUTTONS; i++) {
        pad->heldFrames[i] = 0;
        pad->releasedFrames[i] = 0;
    }
    pad->inputLock = 0;
}
