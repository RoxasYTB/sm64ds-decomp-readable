#include "menu/gfx3d/menu_model.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx3d/gfx3d.h"

Ov007AnimPlayer *Ov007AnimPlayer::Create(void) {
    Ov007AnimPlayer *c = (Ov007AnimPlayer *)MenuMem_Alloc(0, sizeof(Ov007AnimPlayer));
    c->Reset();
    return c;
}

#pragma long_calls on
void AnimPlayer_Free(void *animPlayer) {
    MenuMem_Free(animPlayer);
}
#pragma long_calls off

void Ov007AnimPlayer::Reset() {
    state = ANIM_STATE_STOPPED;
    loopMode = 0;
    flags = 1;
    anim = -1;
    prevAnim = -1;
    frame = 0;
    frameCount = 0;
    framePos = 0;
    speed = 0;
}
