//cpp
#include "dCamera_c.h"
#include "math/CalcLib.h"

extern struct CamMode sCameraModeGrabBowserTailTurn;
extern struct CamMode sCameraModeGrabBowserTail;

/* Main of the state SetGrabBowserTailState enters (sCameraGrabBowserTailState): while the
 * mode is sCameraModeGrabBowserTailTurn, ease mBaseAngleOffset (seeded by
 * GrabBowserTailState_Init) back to 0, and switch to sCameraModeGrabBowserTail once it is
 * there. Then run the shared camera behaviour, UpdateDefaultCamera. */
void dCamera_c::GrabBowserTailState_Main() {
    if (this->mMode == &sCameraModeGrabBowserTailTurn) {
        if (!ApproachAngle(&this->mBaseAngleOffset, 0, 8, 0x2000, 0x400))
            this->mMode = &sCameraModeGrabBowserTail;
    }
    this->UpdateDefaultCamera();
}
