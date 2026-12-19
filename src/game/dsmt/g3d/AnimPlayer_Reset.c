#include "Ov007Model.h"
#include "Ov007MenuMem.h"

extern void AnimPlayer_Reset(Ov007AnimPlayer *animPlayer);

void *AnimPlayer_Create(void) {
    void *c = MenuMem_Alloc(0, sizeof(Ov007AnimPlayer));
    AnimPlayer_Reset(c);
    return c;
}

#pragma long_calls on
void AnimPlayer_Free(void *animPlayer) {
    MenuMem_Free(animPlayer);
}
#pragma long_calls off

void AnimPlayer_Reset(Ov007AnimPlayer *animPlayer) {
    animPlayer->state = ANIM_STATE_STOPPED;
    animPlayer->loopMode = 0;
    animPlayer->flags = 1;
    animPlayer->anim = -1;
    animPlayer->prevAnim = -1;
    animPlayer->frame = 0;
    animPlayer->frameCount = 0;
    animPlayer->framePos = 0;
    animPlayer->speed = 0;
}
