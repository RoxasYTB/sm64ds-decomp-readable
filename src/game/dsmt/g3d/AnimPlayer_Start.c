#include "Ov007Model.h"

/* Starts animation `anim` (frameCount frames long) at startFrame: playing,
 * with the old animation kept in prevAnim and the start frame held for one
 * AnimPlayer_Update tick. */
void AnimPlayer_Start(Ov007AnimPlayer *animPlayer, short anim, int loopMode, short frameCount,
                         int startFrame, int speed) {
    animPlayer->state = 0;
    animPlayer->loopMode = loopMode;
    animPlayer->prevAnim = animPlayer->anim;
    animPlayer->anim = anim;
    animPlayer->frame = (short)startFrame;
    animPlayer->frameCount = frameCount;
    animPlayer->framePos = startFrame << 12;
    animPlayer->speed = speed;
    /* The const view is load-bearing: plain `p->flags |= 1` does not
     * match. */
    animPlayer->flags = ((const Ov007AnimPlayer *)animPlayer)->flags | 1;
}
