#include "game/camera/camera.h"
#include "engine/math/calc.h"

extern struct CamMode s_camera_mode_grab_bowser_tail_turn;
extern struct CamMode s_camera_mode_grab_bowser_tail;

void dCamera_c::grab_bowser_tail_state_main() {
    if (this->m_mode == &s_camera_mode_grab_bowser_tail_turn) {
        if (!approach_angle(&this->m_base_angle_offset, 0, 8, DEG(45), DEG(5.625)))
            this->m_mode = &s_camera_mode_grab_bowser_tail;
    }
    this->update_default_camera();
}
