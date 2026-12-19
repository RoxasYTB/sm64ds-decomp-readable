//cpp
#include "dCamera_c.h"

#define CAMERA_MODE_GO_BEHIND 0x1e /* the mode record GoBehindPlayerState_Init switches to */
#define CAMERA_FLAG_GO_BEHIND 0x100 /* set by GoBehindPlayerState_Init */

/* Entry of the state GoBehindPlayer enters (sCameraBehindPlayerState): switch to mode
 * record 0x1e, place lookAt and pos from it (PlaceBehindTargetPlayer), and
 * set mFlags 0x100. */
int dCamera_c::GoBehindPlayerState_Init() {
    this->SetMode(CAMERA_MODE_GO_BEHIND);
    this->PlaceBehindTargetPlayer();
    this->mFlags |= CAMERA_FLAG_GO_BEHIND;
    return 1;
}
