enum DaDkkCAssetId {
    ASSET_DONKAKU_BMD = 0x02dc,
    ASSET_DONKAKU_KCL = 0x02dd
};

#include "engine/collision/surface_params.h"
#include "game/actors/enemy/grindel.h"
#include "game/game_common.h"
#include "game/game_decls.h"
#include "engine/collision/terrain_query_ray.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/math/approach.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "audio/sound_ids.h"

#define DKK_LAND_WAIT 60
#define DKK_LANDS_BEFORE_TURN 4
#define DKK_TURN_STEP 0x400
#define DKK_TURN_WAIT 40

#define STATE_RISE 0
#define STATE_HOVER 1
#define STATE_SLAM 2
#define STATE_REST 3
#define STATE_RECOVER 4
#define STATE_FALL 5
#define STATE_LAND_PAUSE 6
#define STATE_TURN 7

extern ThwompFileTable s_donkaku_file_table;

daDkk_c* da_dkk_c_class_init()
{
    return new daDkk_c();
}

int daDkk_c::init_resources()
{
    m_file_table = &s_donkaku_file_table;
    int r = init();
    if (create_param & 1) {
        m_state = STATE_LAND_PAUSE;
    } else {
        m_state = STATE_RISE;
        dBgCh_Lin ray;
        FxVec3 va;
        FxVec3 vb;
        int x = m_pos.x;
        vb.x = x;
        int y = m_pos.y;
        vb.y = y;
        int z = m_pos.z;
        va.x = x;
        vb.z = z;
        va.y = y;
        va.z = z;
        vb.y = y + FX32_CONST(2000);
        ray.set_obj_and_line(va, vb, this);
        if (ray.detect_clsn()) {
            FxVec3 ceiling_pos_again = ray.get_clsn_pos();
            FxVec3 ceiling_pos = ray.get_clsn_pos();
            m_rise_y = ceiling_pos.y - FX32_CONST(400);
        }
    }
    return r;
}

int daDkk_c::behavior()
{
    switch (m_state) {
        case STATE_RISE:
            state_rise();
            break;
        case STATE_HOVER:
            state_hover();
            break;
        case STATE_SLAM:
            state_slam();
            break;
        case STATE_REST:
            state_rest();
            break;
        case STATE_RECOVER:
            state_recover();
            break;
        case STATE_FALL:
            state_fall();
            break;
        case STATE_LAND_PAUSE:
            state_land_pause();
            break;
        case STATE_TURN:
            state_turn();
            break;
    }
    update_model_pos_and_rot_y();
    update_drop_shadow();
    if (is_clsn_in_range(0, 0) != 0 || wake_near_yoshi_egg() != 0) {
        update_clsn_pos_and_rot();
    }
    return 1;
}

void daDkk_c::state_fall()
{
    FxVec3 v[2];
    update_pos(0);
    if (m_speed.y >= 0)
        m_vert_accel = -FX32_CONST(4);
    else
        m_vert_accel = -FX32_CONST(8);
    if (m_pos.y > m_ground_y)
        return;
    m_pos.y = m_ground_y;
    v[1].x = m_pos.x;
    v[1].y = m_pos.y;
    v[1].z = m_pos.z;
    earthquake(v[1], FX32_CONST(2000));
    m_timer = DKK_LAND_WAIT;
    m_land_count++;
    m_state = STATE_LAND_PAUSE;
    v[0].x = m_pos.x;
    v[0].y = m_pos.y;
    v[0].z = m_pos.z;
    v[0].y = v[0].y + FX32_CONST(60);
    ParticleFx::EffectSystem::new_simple(PTCL_GRINDEL_LANDING, v[0].x, v[0].y, v[0].z);
    play_bank3_sound_at(NCS_SE_SCT_DSN_FALL, &m_cam_space_pos);
}

void daDkk_c::state_land_pause()
{
    m_timer--;
    if (m_timer != 0)
        return;
    if (m_land_count != DKK_LANDS_BEFORE_TURN) {
        m_state = STATE_FALL;
        m_speed.y = FX32_CONST(60);
        play_bank3_sound_at(NCS_SE_SCT_ENEMY_JUMP, &m_cam_space_pos);
        return;
    }
    m_state = STATE_TURN;
    m_turn_target_angle = (m_angle.y + DEG(180));
}

int daDkk_c::state_turn()
{
    int arrived = approach_linear(m_angle.y, m_turn_target_angle, DKK_TURN_STEP);
    if (arrived == 0)
        return arrived;
    m_prev_angle.y = m_angle.y;
    m_state = STATE_LAND_PAUSE;
    m_land_count = 0;
    m_timer = DKK_TURN_WAIT;
    return 0x28;
}

int daDkk_c::on_aimed_at_with_egg()
{
    return FX32_CONST(206);
}

ModelFileRef g_donkaku_model_file(ASSET_DONKAKU_BMD);
CollisionFileRef g_donkaku_collision_file(ASSET_DONKAKU_KCL);

extern CLPSBlock s_dkk_clps;

ThwompFileTable s_donkaku_file_table = {
    &g_donkaku_model_file, &g_donkaku_collision_file, &s_dkk_clps, 0, 0x1a0000, 0x170000,
};
