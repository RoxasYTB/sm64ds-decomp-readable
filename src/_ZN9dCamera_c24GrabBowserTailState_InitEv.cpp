#include "dCamera_c.h"
#include "dActor_c.h"

extern struct CamMode sCameraModeGrabBowserTailTurn;

int dCamera_c::GrabBowserTailState_Init() {
    this->mMode = &sCameraModeGrabBowserTailTurn;
    this->mBaseAngleOffset = (short)(this->mTargetPlayer->mAngle.y + DEG(180)) - this->mAngleY;
    return 1;
}
