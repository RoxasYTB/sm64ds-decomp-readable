#include "menu/gfx3d/menu_model.h"
#include "menu/gfx3d/gfx3d.h"

void Ov007AnimPlayer::Start(int anim, int loopMode, int frameCount, int startFrame, int speed) {
    state = 0;
    this->loopMode = loopMode;
    prevAnim = this->anim;
    this->anim = anim;
    frame = (short)startFrame;
    this->frameCount = frameCount;
    framePos = startFrame << 12;
    this->speed = speed;

    flags = ((const Ov007AnimPlayer *)this)->flags | 1;
}
