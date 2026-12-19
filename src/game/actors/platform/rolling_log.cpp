#pragma defer_codegen off

#include "game/game_common.h"
#include "game/actors/platform/rolling_log.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/collision/terrain_world.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"

#include "engine/file/resource_spec.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define OBJ_MARUTA_UPDATE_ROLLING_HIT_TIMER_FRAMES 10
#define OBJ_MARUTA_UPDATE_ROLLING_SOUND_TIMER_FRAMES 14
#define OBJ_MARUTA_HANDLE_PLAYER_CONTACT_HIT_TIMER_FRAMES 120

#define OBJ_MARUTA_MEGA_KILL_ANGLE -0x1500
#define OBJ_MARUTA_ROLL_STEP 0x10
#define OBJ_MARUTA_ROLL_IDLE 0x100
#define OBJ_MARUTA_ROLL_MAX 0x200
#define OBJ_MARUTA_ROLL_PHASE_MASK 0x1fff
#define OBJ_MARUTA_ROLL_SOUND_PHASE 0x210
#define MFLAG_OFF_SCREEN 0x8

enum DaObjMarutaCActorId {
    ACTOR_HM_MARUTA = 102,
    ACTOR_PLAYER = 191,
};

void play_bank3_sound_at_position(unsigned int a, const FxVec3* b);
extern "C" int angle_delta(int a, int b);

void da_obj_maruta_c_emit_deleting_destructor(daObjMaruta_c* p)
{
    delete p;
}

void da_obj_maruta_c_emit_destructor(daObjMaruta_c* p)
{
    p->~daObjMaruta_c();
}

void daObjMaruta_c::on_hit_by_mega_char(daPly_c& player)
{
    player.inc_mega_kill_count();
    play_bank3_sound_at_position(NCS_SE_SCT_HIT_LARGE, &m_cam_space_pos);
    kill_by_mega_char(player);
}

void daObjMaruta_c::update_model_transform()
{
    matrix4_x3_from_rotation_xyz_ext(&m_model.mat4x3, m_angle.x, m_angle.y, m_angle.z);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
}

int daObjMaruta_c::cleanup_resources_from(ResourceSpec* arg)
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    arg->model->release();
    arg->collision->release();
    return 1;
}

s32 daObjMaruta_c::render()
{
    m_model.render(0);
    return 1;
}

static inline int is_actor_id(dActor_c* actor, int id)
{
    return actor->actor_id_value == id;
}

int daObjMaruta_c::update_rolling(const int* max_dist)
{
    FxVec3 offset;
    int len;
    int ang;
    s16 v;
    int horz;

    if (update_kill_by_mega_char(OBJ_MARUTA_MEGA_KILL_ANGLE, 0, 0, 0) != 0)
        return 1;
    if ((int)((m_flags & MFLAG_OFF_SCREEN) != 0) != 0)
        return 1;

    if (m_hit_by_player == 0) {
        if (dec_if_above0_byte(&m_hit_timer)) {
            if (m_roll_ang_vel > 0) {
                m_roll_ang_vel -= OBJ_MARUTA_ROLL_STEP;
            } else {
                m_roll_ang_vel += OBJ_MARUTA_ROLL_STEP;
            }
            v = m_roll_ang_vel;
            if (v <= OBJ_MARUTA_ROLL_STEP && v >= -OBJ_MARUTA_ROLL_STEP)
                m_roll_ang_vel = 0;
        } else {
            v = m_roll_ang_vel;
            if (v != OBJ_MARUTA_ROLL_IDLE) {
                if (v > OBJ_MARUTA_ROLL_IDLE) {
                    m_roll_ang_vel -= OBJ_MARUTA_ROLL_STEP;
                } else {
                    m_roll_ang_vel += OBJ_MARUTA_ROLL_STEP;
                }
                v = m_roll_ang_vel;
                if (v < OBJ_MARUTA_ROLL_IDLE + OBJ_MARUTA_ROLL_STEP
                    && v > OBJ_MARUTA_ROLL_IDLE - OBJ_MARUTA_ROLL_STEP)
                    m_roll_ang_vel = DEG(1.40625);
            }
        }
        if (vec3_dist(&m_pos, &m_rest_pos) < FX32_CONST(2))
            m_roll_ang_vel = 0;
    } else {
        horz = vec3_horz_angle(&m_pos, &m_hit_pos);
        angle_delta(horz, m_angle.y);
        ang = angle_delta(horz, m_angle.y);
        if (ang > DEG(90)) {
            m_roll_ang_vel -= OBJ_MARUTA_ROLL_STEP;
        } else {
            m_roll_ang_vel += OBJ_MARUTA_ROLL_STEP;
        }
        v = m_roll_ang_vel;
        if (v < -OBJ_MARUTA_ROLL_MAX)
            v = -OBJ_MARUTA_ROLL_MAX;
        else if (v > OBJ_MARUTA_ROLL_MAX)
            v = OBJ_MARUTA_ROLL_MAX;
        m_roll_ang_vel = v;
    }

    {
        int d = m_roll_ang_vel;
        m_horz_speed = (d / 64) << 12;
    }
    update_pos(0);
    vec3_sub(&offset, &m_pos, &m_rest_pos);
    len = VEC_Mag(&offset);
    ang = vec3_horz_angle(&m_pos, &m_rest_pos);
    ang = angle_delta(ang, m_angle.y);
    if (ang >= DEG(178.59375))
        ang = DEG(180);
    if (ang <= DEG(1.40625))
        ang = 0;
    if (len > *max_dist) {
        m_pos.x = m_prev_pos.x;
        m_pos.y = m_prev_pos.y;
        m_pos.z = m_prev_pos.z;
    }
    if (ang == m_path_ang_diff || ang == DEG(180)) {
        m_pos.x = m_prev_pos.x;
        m_pos.y = m_prev_pos.y;
        m_pos.z = m_prev_pos.z;
        m_hit_timer = OBJ_MARUTA_UPDATE_ROLLING_HIT_TIMER_FRAMES;
    }
    m_angle.x += m_roll_ang_vel;
    if ((m_angle.x & OBJ_MARUTA_ROLL_PHASE_MASK) < OBJ_MARUTA_ROLL_SOUND_PHASE && m_roll_ang_vel != 0) {
        if (m_sound_timer == 0) {
            Audio::play_bank3(NCS_SE_SCT_LOGROLL, m_cam_space_pos);
            m_sound_timer = OBJ_MARUTA_UPDATE_ROLLING_SOUND_TIMER_FRAMES;
        }
    } else {
        dec_if_above0_short(&m_sound_timer);
    }
    update_model_transform();
    {
        if (is_actor_id(this, ACTOR_HM_MARUTA)) {
            if (is_clsn_in_range_on_screen(0, 0) != 0)
                update_clsn_pos_and_rot();
        } else {
            if (is_clsn_in_range(0, 0) != 0)
                update_clsn_pos_and_rot();
        }
    }
    m_hit_by_player = 0;
    return 1;
}

int daObjMaruta_c::init_resources_from(ResourceSpec* arg)
{
    struct FxVec3 d;
    m_model.set_file(dExtSimpleModel_c::load_file(*arg->model), 1, -1);
    update_model_transform();
    update_clsn_pos_and_rot();
    m_mesh_collider.set_file(
            dBgW_Kc::load_file(*arg->collision), m_clsn_mat, FX32_CONST(1.0), m_angle.y, *(arg->clps)
    );
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_velocity);
    m_mesh_collider.set_stood_on_callback(&daObjMaruta_c::on_stood_upon);
    m_rest_pos.x = m_pos.x;
    m_rest_pos.y = m_pos.y;
    m_rest_pos.z = m_pos.z;
    vec3_sub(&d, &m_pos, &m_rest_pos);
    VEC_Mag(&d);
    m_path_ang_diff = angle_delta(vec3_horz_angle(&m_pos, &m_rest_pos), m_angle.y);
    return 1;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

void daObjMaruta_c::handle_player_contact(dActor_c* other)
{
    int half;

    if (is_player_actor(other)) {
        FxVec3* position = &other->m_pos;
        m_hit_pos = *position;
        m_hit_by_player = 1;
        m_hit_timer = OBJ_MARUTA_HANDLE_PLAYER_CONTACT_HIT_TIMER_FRAMES;

        half = m_horz_speed >> 1;
        position->x += FX_MUL(half, FX_SinIdx((u16)m_angle.y >> 4));
        position->z += FX_MUL(half, FX_CosIdx((u16)m_angle.y >> 4));
    }
}

#pragma long_calls on
void daObjMaruta_c::on_stood_upon(dBgW* collider, dActor_c* log, dActor_c* other)
{
    static_cast<daObjMaruta_c*>(log)->handle_player_contact(other);
}
#pragma long_calls off
