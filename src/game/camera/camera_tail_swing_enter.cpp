#include "game/camera/camera.h"
#include "game/actor/game_actor.h"

extern struct CamMode sCameraModeGrabBowserTailTurn;

int dCamera_c::GrabBowserTailState_Init() {
    this->mMode = &sCameraModeGrabBowserTailTurn;
    this->mBaseAngleOffset = (short)(this->mTargetPlayer->mAngle.y + DEG(180)) - this->mAngleY;
    return 1;
}
