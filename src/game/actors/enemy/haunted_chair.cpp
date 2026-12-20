enum DaChairCAssetId {
    ASSET_CHAIR_BMD = 0x02d0
};

#include "game/actor/spawn_params.h"
#include "game/game_common.h"
#include "nitro/fx/fx_types.h"
#include "game/actors/enemy/haunted_chair.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/surface_attributes.h"
#include "game/player/player_actor.h"
#include "engine/collision/terrain_query_actor.h"
#include "audio/sound_player.h"
#include "msl/msl_core.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"

#define CHAIR_STATE_INIT 0
#define CHAIR_STATE_WAIT 1
#define CHAIR_STATE_LAUNCH 2
#define CHAIR_STATE_TIP_OVER 3

extern ModelFileRef g_chair_model_file;

enum ChairActorId {
    PIANO_ACTOR_ID = 0xf9,
    kPlayerActorId = 0xbf,
};

enum ChairSfxId {
    SFX_WOBBLE = 0x5f,
    SFX_WINDUP = 0x5c,
    SFX_HOP = 0x5d,
};

#define CHAIR_SHADOW_ALPHA 0xf
#define CHAIR_TIP_START_LEFT 0xfa24
#define CHAIR_TIP_START_RIGHT 0x5dc
#define CHAIR_WOBBLE_PERIOD_BIT 8
#define CHAIR_WOBBLE_STEP 4
#define CHAIR_WOBBLE_ANGLE 0x32
#define CHAIR_WOBBLE_FRAMES 30
#define CHAIR_STATE_VALUE2_START 0xc8
#define CHAIR_ACTION_FRAMES 40
#define CHAIR_SWING_ACCEL 0x14
#define CHAIR_BRAKE_MULT 2
#define CHAIR_WINDUP_TILT (-0xfa0)
#define CHAIR_WINDUP_SNAP_SPEED 0xc8
#define CHAIR_TIP_SNAP_SPEED 0xfa0
#define CHAIR_WINDUP_END 70
#define CHAIR_WINDUP_RISE_END 50
#define CHAIR_SPIN_FRAMES 20
#define CHAIR_SPIN_STEP 0x2710
#define CHAIR_OFFSET_SCALE 0x50
#define CHAIR_LIFT_SCALE 0x28

extern "C" {
int angle_delta(int a, int b);
}

daChair_c* da_chair_c_class_init(void)
{
    return new daChair_c();
}

s32 daChair_c::init_resources()
{
    BMDFile* file = dExtSimpleModel_c::load_file(g_chair_model_file);
    m_model.set_file(file, 1, -1);
    m_shadow_model.init_cylinder();
    m_with_mesh_clsn.init(this, FX32_CONST(50), FX32_CONST(100), 0, 0);
    m_clsn_offset.x = 0;
    m_clsn_offset.y = 0;
    m_clsn_offset.z = 0;
    m_cylinder.init(this, m_clsn_offset, FX32_CONST(50), FX32_CONST(100), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0);
    m_state = CHAIR_STATE_INIT;
    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;
    m_shadow_mat = g_identity_matrix4x3;
    return 1;
}

s32 daChair_c::behavior()
{
    make_vanish_luigi_work_by_ptr(&m_cylinder);
    switch (m_state) {
        case CHAIR_STATE_INIT:
            update_init();
            break;
        case CHAIR_STATE_WAIT:
            update_wait();
            break;
        case CHAIR_STATE_LAUNCH:
            update_launch();
            break;
        case CHAIR_STATE_TIP_OVER:
            update_tip_over();
            break;
    }
    update_model();
    m_cylinder.clear();
    m_cylinder.set_pos_relative_to_actor(m_clsn_offset);
    m_cylinder.refresh_frame();
    return 1;
}

s32 daChair_c::render()
{
    m_model.render(0);
    return 1;
}

s32 daChair_c::cleanup_resources()
{
    g_chair_model_file.release();
    return 1;
}

void daChair_c::update_model()
{
    matrix4_x3_from_rotation_zxy_ext(&m_model.mat4x3, m_angle.x, m_angle.y, m_angle.z);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
    m_shadow_mat.t.x = m_pos.x >> 3;
    m_shadow_mat.t.y = m_home_pos.y >> 3;
    m_shadow_mat.t.z = m_pos.z >> 3;
    drop_shadow_rad_height(m_shadow_model, m_shadow_mat, FX32_CONST(50), FX32_CONST(30), CHAIR_SHADOW_ALPHA);
}

void daChair_c::smash_apart()
{
    ParticleFx::EffectSystem::new_simple(PTCL_CHAIR_BREAK_A, m_pos.x, m_pos.y, m_pos.z);
    ParticleFx::EffectSystem::new_simple(PTCL_CHAIR_BREAK_B, m_pos.x, m_pos.y, m_pos.z);
    poof_dust();
    mark_for_destruction();
}

int daChair_c::approach_state_value(s16* pos, s16* vel, s32 goal, s16 thresh, s16 accel, s16 mult)
{
    short old = pos[0];
    pos[0] = old + vel[0];
    short now = pos[0];
    if (now == goal || ((now - goal) * (old - goal) < 0 && vel[0] > -thresh && vel[0] < thresh)) {
        pos[0] = goal;
        vel[0] = 0;
        return 1;
    }
    if (now >= goal)
        accel = -accel;
    if (vel[0] * accel < 0)
        accel *= mult;
    vel[0] += accel;
    return 0;
}

void daChair_c::update_init()
{
    dActor_c* piano;

    m_state = CHAIR_STATE_WAIT;
    m_action_timer = 1;
    m_target_angle = 0;
    m_state_value0 = 0;
    m_state_value1 = 0;
    m_state_value2 = 0;
    piano = dActor_c::find_with_actor_id(PIANO_ACTOR_ID, 0);
    mTargetID = 0;
    if (piano == 0)
        return;
    if (vec3_dist(&m_pos, &piano->m_pos) < FX32_CONST(300)) {
        mTargetID = piano->unique_id;
        m_action_timer = 0;
    }
}

void daChair_c::update_wait()
{
    FxVec3 target_pos;
    dActor_c* goal;
    short delta;
    daPly_c* player;
    int wobble;
    FxVec3* av;

    goal = dActor_c::find_with_id(mTargetID);
    if (goal != 0) {
        av = &goal->m_pos;
        target_pos.x = av->x;
        target_pos.y = av->y;
        target_pos.z = av->z;
        if (vec3_dist(&m_pos, &target_pos) >= FX32_CONST(250))
            return;
        delta = (vec3_horz_angle(&m_pos, &target_pos) - m_angle.y + DEG(45));
        if (delta & 0x4000) {
            m_tracked_angle = &m_angle.z;
            if (delta > 0)
                m_target_angle = DEG(90);
            else
                m_target_angle = -DEG(90);
        } else {
            m_tracked_angle = &m_angle.x;
            if (delta < 0)
                m_target_angle = DEG(123.75);
            else
                m_target_angle = -DEG(90);
        }
        if (m_target_angle < 0)
            m_state_value0 = CHAIR_TIP_START_LEFT;
        else
            m_state_value0 = CHAIR_TIP_START_RIGHT;
        m_state = CHAIR_STATE_TIP_OVER;
        return;
    }

    if (m_action_timer != 0) {
        player = closest_player();
        if (player != 0) {
            if (vec3_dist(&m_pos, &player->m_pos) < FX32_CONST(500))
                m_action_timer = 0;
        }
        m_state_timer = 0;
        return;
    }

    m_state_timer++;
    if (m_state_timer & CHAIR_WOBBLE_PERIOD_BIT) {
        if (m_angle.x >= 0) {
            wobble = -CHAIR_WOBBLE_STEP;
        } else {
            play_bank3_sound_at(SFX_WOBBLE, &m_cam_space_pos);
            wobble = CHAIR_WOBBLE_STEP;
        }
        m_pos.x -= wobble << 12;
        m_pos.z -= wobble << 12;
        m_angle.z = (wobble * CHAIR_WOBBLE_ANGLE);
        m_angle.x = m_angle.z;
    } else {
        m_angle.z = 0;
        m_angle.x = m_angle.z;
    }

    if (m_state_timer < CHAIR_WOBBLE_FRAMES)
        return;
    m_state = CHAIR_STATE_LAUNCH;
    m_state_value0 = 0;
    m_state_value1 = 0;
    m_state_value2 = CHAIR_STATE_VALUE2_START;
    m_action_timer = CHAIR_ACTION_FRAMES;
    m_state_timer = 0;
}

void daChair_c::update_launch()
{
    d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);
    m_state_timer++;

    if (m_state_timer <= CHAIR_WINDUP_END) {
        if (m_state_timer < CHAIR_WINDUP_RISE_END)
            m_speed.y = FX32_CONST(6);
        else
            m_speed.y = 0;
        approach_state_value(
                &m_angle.x,
                &m_state_value0,
                CHAIR_WINDUP_TILT,
                CHAIR_WINDUP_SNAP_SPEED,
                CHAIR_SWING_ACCEL,
                CHAIR_BRAKE_MULT
        );
        approach_state_value(&m_angle.z, &m_state_value2, 0, 0, CHAIR_SWING_ACCEL, 1);
        if (m_state_timer == CHAIR_WINDUP_END)
            play_bank3_sound_at(SFX_WINDUP, &m_cam_space_pos);
    } else {
        if (m_action_timer != 0) {
            m_action_timer--;
            if (m_action_timer == 0) {
                dActor_c* player;
                VecFx32* pp;
                FxVec3 player_pos;
                FxVec3 diff;
                s32 reach;
                play_bank3_sound_at(SFX_HOP, &m_cam_space_pos);
                player = closest_player();
                if (player == 0)
                    return;

                pp = (VecFx32*)&player->m_pos;
                player_pos.x = pp->x;
                player_pos.y = pp->y;
                player_pos.z = pp->z;
                vec3_sub(&diff, &player_pos, &m_pos);
                m_prev_angle.y = CoreLib::atan2(diff.x, diff.z);
                m_prev_angle.x = CoreLib::atan2(diff.y, vec3_horz_len(&diff)) * -1;
                reach = FX_MUL(FX_CosIdx((u16)m_prev_angle.x >> 4), FX32_CONST(50));
                m_speed.x = FX_MUL(reach, FX_SinIdx((u16)m_prev_angle.y >> 4));
                m_speed.y = FX_MUL(FX_SinIdx((u16)m_prev_angle.x >> 4), -FX32_CONST(50));
                m_speed.z = FX_MUL(reach, FX_CosIdx((u16)m_prev_angle.y >> 4));
            } else {
                if (m_action_timer > CHAIR_SPIN_FRAMES) {
                    m_angle.y += CHAIR_SPIN_STEP;
                }
            }
        } else {
            if (m_with_mesh_clsn.is_on_ground() != 0) {
                smash_apart();
            } else if (m_with_mesh_clsn.is_on_wall() != 0) {
                dBgPi* wall = m_with_mesh_clsn.get_wall_result();
                VecFx32 normal;
                wall->surface.copy_normal_to((FxVec3&)normal);
                if (get_subtraction(m_prev_angle.y, CoreLib::atan2(normal.x, normal.z)) > DEG(90))
                    smash_apart();
            }
        }
    }

    VEC_Add(&m_pos, &m_speed, &m_pos);

    {
        u32 id = m_cylinder.other_owner;
        dActor_c* actor;
        int isPlayer;
        if (id == 0)
            return;
        actor = dActor_c::find_with_id(id);
        if (actor == 0)
            return;
        isPlayer = (actor->actor_id_value == kPlayerActorId);
        if (isPlayer == 0)
            return;
        isPlayer = ((daPly_c*)actor)->m_is_vanish;
        if (isPlayer != 0)
            return;
        {
            FxVec3 pos;
            pos.x = m_pos.x;
            pos.y = m_pos.y;
            pos.z = m_pos.z;
            ((daPly_c*)actor)->hurt(pos, 2, FX32_CONST(12), 1, 0, 1);
        }
    }
}

void daChair_c::update_tip_over()
{
    s16* tracked = m_tracked_angle;
    int angle;
    s16* ip;
    s16 sample;
    s16 wrapped;
    int offset;

    approach_state_value(
            tracked,
            &m_state_value0,
            m_target_angle,
            CHAIR_TIP_SNAP_SPEED,
            CHAIR_SWING_ACCEL,
            CHAIR_BRAKE_MULT
    );
    angle = angle_delta(*m_tracked_angle, 0);
    ip = m_tracked_angle;
    sample = FX_SinIdx((u16)*ip >> 4);
    wrapped = angle;
    offset = sample * CHAIR_OFFSET_SCALE;
    if (ip != &m_angle.x) {
        m_clsn_offset.x = -offset;
        m_clsn_offset.y = 0;
        m_clsn_offset.z = 0;
    } else {
        m_clsn_offset.x = 0;
        m_clsn_offset.y = 0;
        m_clsn_offset.z = offset;
    }
    if (wrapped >= DEG(90)) {
        s16 past = (wrapped - DEG(90));
        s16 tip = FX_SinIdx((u16)past >> 4);
        m_pos.y = tip * CHAIR_LIFT_SCALE + (m_home_pos.y + FX32_CONST(40));
    } else {
        s16 tip = FX_SinIdx((u16)wrapped >> 4);
        m_pos.y = tip * CHAIR_LIFT_SCALE + m_home_pos.y;
    }
}

ModelFileRef g_chair_model_file(ASSET_CHAIR_BMD);

extern "C" SpawnInfo<daChair_c> g_profile_chair
        = { da_chair_c_class_init, 326, 326, 0x00000002, 0x00064000, 0x00064000, 0x01000000, 0x01000000 };

#pragma explicit_zero_data on
extern "C" u32 s_chair_zero_data[4] = { 0, 0, 0, 0 };
#pragma explicit_zero_data off

extern "C" {
u32 s_chair_bss_tail[7];
}
