#include "base_types.h"
#include "game/camera/camera.h"
#include "game/player/player_actor.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_coprocessor.h"

#define LOOKTARGET_VERT_LIMIT 0x2800

extern "C" {
}

int dCamera_c::look_target_state_main() {
    Vector3 eye;
    Vector3 aim;
    Vector3 *target;
    s32 horz_angle;
    s32 eye_dist;
    {
        Vector3 *p = &this->m_target_player->m_pos;
        eye.x = p->x;
        eye.y = p->y;
        eye.z = p->z;
        eye.y += FX32_CONST(100);
    }
    eye_dist = FX32_CONST(72);
    target = this->m_look_target;
    if (target == 0) {
        aim.x = eye.x;
        aim.y = eye.y;
        aim.z = eye.z;
        if (((daPly_c *)this->m_target_player)->m_owl_far_camera != 0) {
            eye_dist = FX32_CONST(208);
        }
        horz_angle = this->m_target_player->m_angle.y;
    } else {
        Vector3 diff;
        Vector3 sum;
        Vector3 new_aim;
        s32 dist;
        s32 scale;
        s16 fall;
        vec3_add(&sum, target, &eye);
        aim.x = sum.x;
        aim.y = sum.y;
        aim.z = sum.z;
        vec3_asr_in_place(&aim, 1);
        dist = vec3_dist(&eye, &aim);
        if (dist > FX32_CONST(48)) {
            vec3_sub(&diff, &aim, &eye);
            scale = FX_Div(FX32_CONST(48), dist);
            vec3_mul_scalar_in_place(&diff, scale);
            vec3_add(&new_aim, &eye, &diff);
            aim.x = new_aim.x;
            aim.y = new_aim.y;
            aim.z = new_aim.z;
        }
        fall = DEG(45);
        {
            Vector3 *player_pos = &this->m_target_player->m_pos;
            s32 fall_dist = vec3_dist(this->m_look_target, player_pos);
            s32 t = fall_dist - FX32_CONST(512);
            if (t > 0) {
                s16 scaled = (((((s64)t) << 2) + FX32_CONST(0.5)) >> FX32_SHIFT);
                if (scaled > fall) {
                    scaled = fall;
                }
                fall -= scaled;
            }
        }
        s16 diff_angle = vec3_horz_angle(this->m_look_target, &eye) - this->m_angle_y;
        fall = (diff_angle >= 0) ? (-fall) : (fall);
        if ((!new_aim.x) && (!new_aim.x)) {
        }
        horz_angle = (s16)(vec3_horz_angle(this->m_look_target, &eye) + fall);
    }
    {
        s32 vert = vec3_vert_angle(&aim, &eye);
        if (vert < (-LOOKTARGET_VERT_LIMIT)) {
            vert = -LOOKTARGET_VERT_LIMIT;
        } else if (vert > LOOKTARGET_VERT_LIMIT) {
            vert = LOOKTARGET_VERT_LIMIT;
        }
        this->approach_look_at_and_angles(&aim, horz_angle, vert);
    }
    {
        u32 r = this->scale_dist_by_fov(eye_dist);
        if (this->approach_dist(r) == 0) {
            this->clamp_pos_above_target();
        }
    }
    return 1;
}
