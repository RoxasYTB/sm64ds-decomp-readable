#include "game/camera/camera.h"
#include "engine/math/calc.h"

extern struct CamMode sCameraModeGrabBowserTailTurn;
extern struct CamMode sCameraModeGrabBowserTail;

void dCamera_c::GrabBowserTailState_Main() {
    if (this->mMode == &sCameraModeGrabBowserTailTurn) {
        if (!ApproachAngle(&this->mBaseAngleOffset, 0, 8, DEG(45), DEG(5.625)))
            this->mMode = &sCameraModeGrabBowserTail;
    }
    this->UpdateDefaultCamera();
}
