#include "game/camera/camera.h"

#define CAMERA_MODE_GO_BEHIND 0x1e
#define CAMERA_FLAG_GO_BEHIND 0x100

int dCamera_c::GoBehindPlayerState_Init() {
    this->SetMode(CAMERA_MODE_GO_BEHIND);
    this->PlaceBehindTargetPlayer();
    this->mFlags |= CAMERA_FLAG_GO_BEHIND;
    return 1;
}
