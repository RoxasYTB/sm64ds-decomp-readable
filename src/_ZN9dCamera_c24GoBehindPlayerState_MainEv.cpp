//cpp
#include "dCamera_c.h"
#include "daPly_c.h"

/* Main of the state GoBehindPlayer enters (sCameraBehindPlayerState): frame the target
 * player's position and ground height in the current mode (UpdateFollowLookAt,
 * with its mFlags 0x20000 argument), then pull the eye to distance 0x80000
 * (ApproachDist). */
int dCamera_c::GoBehindPlayerState_Main() {
    daPly_c *player = (daPly_c *)this->mTargetPlayer;
    this->UpdateFollowLookAt(&player->mPos, player->mGroundY, (char *)this->mMode, FX32_CONST(32));
    this->ApproachDist(FX32_CONST(128.0));
    return 1;
}
