#include "game/camera/camera.h"
#include "game/actor/game_actor.h"

extern struct CamMode s_camera_mode_grab_bowser_tail_turn;

int dCamera_c::grab_bowser_tail_state_init()
{
    this->m_mode = &s_camera_mode_grab_bowser_tail_turn;
    this->m_base_angle_offset = (short)(this->m_target_player->m_angle.y + DEG(180)) - this->m_angle_y;
    return 1;
}
