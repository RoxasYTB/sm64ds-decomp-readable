#include "game/camera/camera.h"

#define CAMERA_MODE_GO_BEHIND 0x1e
#define CAMERA_FLAG_GO_BEHIND 0x100

int dCamera_c::go_behind_player_state_init()
{
    this->set_mode(CAMERA_MODE_GO_BEHIND);
    this->place_behind_target_player();
    this->m_flags |= CAMERA_FLAG_GO_BEHIND;
    return 1;
}
