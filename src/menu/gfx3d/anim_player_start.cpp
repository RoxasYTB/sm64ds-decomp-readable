#include "menu/gfx3d/menu_model.h"
#include "menu/gfx3d/gfx3d.h"

void Ov007AnimPlayer::Start(int anim, int loopMode, int frameCount, int start_frame, int speed) {
    state = 0;
    this->loopMode = loopMode;
    prev_anim = this->anim;
    this->anim = anim;
    frame = (short)start_frame;
    this->frameCount = frameCount;
    frame_pos = start_frame << 12;
    this->speed = speed;

    flags = ((const Ov007AnimPlayer *)this)->flags | 1;
}
