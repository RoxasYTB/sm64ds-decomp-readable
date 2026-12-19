#include "game/camera/camera.h"
#include "game/player/player_actor.h"

int dCamera_c::go_behind_player_state_main() {
    daPly_c *player = (daPly_c *)this->m_target_player;
    this->update_follow_look_at(&player->m_pos, player->m_ground_y, (char *)this->m_mode, FX32_CONST(32));
    this->approach_dist(FX32_CONST(128.0));
    return 1;
}
