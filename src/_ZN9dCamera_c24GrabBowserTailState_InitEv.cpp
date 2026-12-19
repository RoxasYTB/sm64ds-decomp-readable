//cpp
#include "dCamera_c.h"
#include "dActor_c.h"

extern struct CamMode sCameraModeGrabBowserTailTurn;

/* Entry of the state SetGrabBowserTailState enters (sCameraGrabBowserTailState): enter mode
 * sCameraModeGrabBowserTailTurn with mBaseAngleOffset set to the yaw behind the target player
 * minus the current mAngleY, so the camera starts where it is;
 * GrabBowserTailState_Main then eases the offset back to 0. */
int dCamera_c::GrabBowserTailState_Init() {
    this->mMode = &sCameraModeGrabBowserTailTurn;
    this->mBaseAngleOffset = (short)(this->mTargetPlayer->mAngle.y + DEG(180)) - this->mAngleY;
    return 1;
}
