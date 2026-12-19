#include "game/camera/camera.h"
#include "game/player/player_actor.h"

int dCamera_c::GoBehindPlayerState_Main() {
    daPly_c *player = (daPly_c *)this->mTargetPlayer;
    this->UpdateFollowLookAt(&player->mPos, player->mGroundY, (char *)this->mMode, FX32_CONST(32));
    this->ApproachDist(FX32_CONST(128.0));
    return 1;
}
