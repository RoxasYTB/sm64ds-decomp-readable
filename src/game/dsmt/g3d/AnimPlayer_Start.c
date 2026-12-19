#include "Ov007Model.h"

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

    animPlayer->flags = ((const Ov007AnimPlayer *)animPlayer)->flags | 1;
}
