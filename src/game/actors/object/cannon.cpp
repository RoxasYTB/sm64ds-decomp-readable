enum DACnnAssetId {
    ASSET_HOUDAI_BMD = 0x045e
};

#include "game/game_common.h"
#include "game/actors/object/cannon.h"
#include "game/actors/enemy/bob_omb.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"

#define STATE_AIM 0
#define STATE_FIRE 1
#define STATE_WAIT_FOR_RIDER 2
#define STATE_LOAD 3

#define LOAD_STEP_RISE 0
#define LOAD_STEP_TURN 1
#define LOAD_STEP_TILT_UP 2
#define LOAD_STEP_WAIT_FOR_SHOT 3
#define LOAD_STEP_LOWER 4

#define MFLAG_CLIP_BEHAVIOR 0x1

typedef void (daCnn_c::*MachineState)();

extern ModelFileRef g_water_bomb_model_file;
extern ModelFileRef g_abuku_model_file;
extern u16 s_cnn_up_axis[3];

extern "C" {
int angle_delta(int a, int b);
short get_angle_to_camera(int player_no);

int player_start_cannon_aim(daPly_c* player);
}

ModelFileRef g_houdai_model_file(ASSET_HOUDAI_BMD);

extern MachineState s_cnn_state_aim_pmf;
extern MachineState s_cnn_state_fire_pmf;
extern MachineState s_cnn_state_wait_for_rider_pmf;
extern MachineState s_cnn_state_load_pmf;

MachineState s_cnn_states[4] = {
    s_cnn_state_aim_pmf,
    s_cnn_state_fire_pmf,
    s_cnn_state_wait_for_rider_pmf,
    s_cnn_state_load_pmf,
};

enum {
    kPlayerActorID = 0xbf,
    kBobOmbActorID = 0xce,
    WATER_BOMB_ACTOR_ID = 0xd0,
};

#define CNN_PITCH_RANGE_MASK 0xfff
#define CNN_PITCH_MIN 0x1000
#define CNN_YAW_RANGE_MASK 0x3fff
#define CNN_AIM_STEP 0x100
#define CNN_FIRE_FRAMES 120
#define CNN_SHOT_FRAME 60
#define CNN_BALL_SPAWN_PARAM 3
#define CNN_SHOT_SPEED 100
#define CNN_LOAD_DELAY 10
#define CNN_LOAD_TURN_STEP 0x200
#define CNN_SETTLE_STEP 0x800

daCnn_c* da_cnn_c_class_init()
{
    return new daCnn_c();
}

int daCnn_c::init_resources()
{
    BMDFile* file = dExtSimpleModel_c::load_file(g_houdai_model_file);
    m_model.set_file(file, 1, -1);
    m_barrel_rest_y = m_model.data.bones[1].trans_y;
    m_variant = param1 & 3;
    m_timer = 0;
    m_pos.y -= FX32_CONST(80);
    m_spawn_pos.x = m_pos.x;
    m_spawn_pos.y = m_pos.y;
    m_spawn_pos.z = m_pos.z;
    m_home_angle_y = m_prev_angle.y;
    m_load_step = LOAD_STEP_RISE;

    if (m_variant != 2) {
        if (m_variant == 1)
            m_angle.x = DEG(45);
        m_target_pitch = DEG(45);
        m_target_angle_y = m_angle.y;
        m_state = STATE_AIM;
        pick_next_aim();
        md_cc_ac_c.init(this, FX32_CONST(160), FX32_CONST(300), DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT, 0);
    } else {
        m_pos.y -= FX32_CONST(400);
        m_target_angle_y = m_angle.z;
        m_target_pitch = DEG(45);
        m_state = STATE_WAIT_FOR_RIDER;
        m_flags &= ~MFLAG_CLIP_BEHAVIOR;
        md_cc_ac_c.init(this, FX32_CONST(80), FX32_CONST(300), DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT, 0);
    }

    dExtSimpleModel_c::load_file(g_water_bomb_model_file);
    dExtSimpleModel_c::load_file(g_abuku_model_file);
    return 1;
}

int daCnn_c::behavior()
{
    if (m_variant != 1)
        (this->*s_cnn_states[m_state])();

    update_model();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

int daCnn_c::render()
{
    if (m_state == STATE_LOAD && m_load_step >= LOAD_STEP_WAIT_FOR_SHOT)
        return 1;

    m_model.update_verts();
    m_model.render(0);
    return 1;
}

int daCnn_c::cleanup_resources()
{
    g_houdai_model_file.release();
    g_water_bomb_model_file.release();
    g_abuku_model_file.release();
    return 1;
}

void daCnn_c::pick_next_aim()
{
    int angle_y;
    m_target_pitch
            = (((unsigned int)random_int_internal(&g_actor_rng.value) >> 16 & CNN_PITCH_RANGE_MASK)
               + CNN_PITCH_MIN);
    angle_y = m_angle.y;
    do {
        m_target_angle_y
                = (m_home_angle_y + DEG(315)
                   + ((unsigned int)random_int_internal(&g_actor_rng.value) >> 16 & CNN_YAW_RANGE_MASK));
    } while (angle_delta(angle_y, m_target_angle_y) < DEG(11.25));
}

void daCnn_c::state_aim()
{
    short prev_angle_y = m_prev_angle.y;
    approach_linear(m_prev_angle.x, m_target_pitch, CNN_AIM_STEP);
    approach_linear(m_prev_angle.y, m_target_angle_y, CNN_AIM_STEP);
    m_angle.x = m_prev_angle.x;
    m_angle.y = m_prev_angle.y;
    {
        short target = m_target_angle_y;
        if (prev_angle_y != target && m_prev_angle.y == target)
            Audio::play_bank3(NCS_SE_SCT_THO_SET1_1, m_cam_space_pos);
    }
    if (m_prev_angle.x != m_target_pitch)
        return;
    if (m_prev_angle.y == m_target_angle_y) {
        m_state = STATE_FIRE;
        m_timer = CNN_FIRE_FRAMES;
    }
}

void daCnn_c::state_fire()
{
    Vector316 rot;
    FxVec3 position;

    volatile int vel[3];
    daPly_c* closest;
    int timer;

    if (m_timer != 0)
        m_timer -= 1;

    closest = closest_player();
    if (vec3_dist(&m_pos, &closest->m_pos) >= FX32_CONST(2048))
        return;

    timer = m_timer;
    if (timer == 0) {
        m_state = STATE_AIM;
        pick_next_aim();
        Audio::play_bank3(NCS_SE_SCT_THO_SET1, m_cam_space_pos);
        return;
    }

    if (timer == CNN_SHOT_FRAME) {
        dActor_c* ball;
        const s16* sinCos;
        s16 elevation;
        int idx;

        position = m_pos;
        position.y += FX32_CONST(128);

        {
            dActor_c* spawned
                    = dActor_c::spawn(WATER_BOMB_ACTOR_ID, CNN_BALL_SPAWN_PARAM, position, 0, m_area_id, -1);
            const s16* table = FX_SinCosTable_;
            s16 pitch = m_prev_angle.x;
            int up = (s16)(DEG(90) - pitch);
            int i = (u16)up >> 4;
            int sine = table[i * 2];
            sinCos = table;
            ball = spawned;
            ball->m_speed.x = 0;
            ball->m_speed.y = sine * CNN_SHOT_SPEED;
            ball->m_speed.z = 0;
        }

        elevation = (DEG(90) - m_prev_angle.x);
        idx = (u16)elevation >> 4;
        ball->m_horz_speed = sinCos[idx * 2 + 1] * CNN_SHOT_SPEED;

        {
            s16 yaw = m_prev_angle.y;
            ball->m_prev_angle.x = 0;
            ball->m_prev_angle.y = yaw;
            ball->m_prev_angle.z = 0;
        }

        ball->update_pos(0);

        {
            const FxVec3* vp = &ball->m_speed;
            int vel_x = vp->x;
            int px = position.x;
            vel[0] = vel_x;
            int vel_y = vp->y;
            int py = position.y;
            vel[1] = vel_y;
            int vel_z = vp->z;
            int x = px + (vel_x << 1);
            int pz = position.z;
            vel[2] = vel_z;
            int y = py + (vel_y << 1);
            m_muzzle_pos.x = x;
            m_muzzle_pos.y = y;
            m_muzzle_pos.z = pz + (vel_z << 1);
        }

        rot.x = s_cnn_up_axis[0];
        rot.y = s_cnn_up_axis[1];
        rot.z = s_cnn_up_axis[2];
        rot.x = FX_SinIdx((u16)m_prev_angle.y >> 4);
        rot.z = FX_CosIdx((u16)m_prev_angle.y >> 4);

        ParticleFx::EffectSystem::New(
                0,
                PTCL_CANNON_SHOT_A,
                m_muzzle_pos.x,
                m_muzzle_pos.y,
                m_muzzle_pos.z,
                (const Vector316f*)(&rot),
                0
        );
        ParticleFx::EffectSystem::New(
                0,
                PTCL_CANNON_SHOT_B,
                m_muzzle_pos.x,
                m_muzzle_pos.y,
                m_muzzle_pos.z,
                (const Vector316f*)(&rot),
                0
        );

        Audio::play_bank3(NCS_SE_SCT_TAIHOU, m_cam_space_pos);
        m_recoil_speed = -FX32_CONST(1.5);
        return;
    }

    m_recoil += m_recoil_speed;
    m_recoil_speed += FX32_CONST(0.75);
    if (m_recoil_speed >= FX32_CONST(0.5))
        m_recoil_speed = FX32_CONST(0.5);
    if (m_recoil >= 0) {
        m_recoil_speed = 0;
        m_recoil = m_recoil_speed;
    }
}

void daCnn_c::state_wait_for_rider()
{
    u32 id = md_cc_ac_c.other_owner;
    dActor_c* other;
    if (id == 0)
        return;
    other = dActor_c::find_with_id(id);
    if (other == 0)
        return;
    int isPlayer = other->actor_id_value == kPlayerActorID;
    if (isPlayer) {
        daPly_c* player = (daPly_c*)other;
        dActor_c* held = (dActor_c*)player->m_held_obj;
        if (held != 0) {
            int is_bob_omb = held->actor_id_value == kBobOmbActorID;
            if (is_bob_omb) {
                ((daBmb_c*)held)->explode();
                return;
            }
        }
        if (player->try_enter_cannon_state() == 0)
            return;
        m_state = STATE_LOAD;
        m_load_step = LOAD_STEP_RISE;
        m_player = player;
        md_cc_ac_c.flags |= DCC_DISABLED;
        Audio::play_bank3(NCS_SE_SCT_THO_SET0, m_cam_space_pos);
    }
}

void daCnn_c::state_load()
{
    FxVec3 position;
    FxVec3 quake_pos;

    if (m_load_step < LOAD_STEP_LOWER) {
        daPly_c* rider;
        int x, y, z;
        z = m_pos.z;
        y = m_pos.y + FX32_CONST(208);
        rider = m_player;
        x = m_pos.x;
        rider->m_pos.x = x;
        rider->m_pos.y = y;
        rider->m_pos.z = z;
        if (m_load_step < LOAD_STEP_WAIT_FOR_SHOT) {
            s16 angle_y = m_angle.y;
            s16 angle_x = m_angle.x;
            rider = m_player;
            rider->m_angle.x = angle_x;
            rider->m_angle.y = angle_y;
            rider->m_angle.z = 0;
            angle_y = m_angle.y;
            angle_x = m_angle.x;
            rider = m_player;
            rider->m_prev_angle.x = angle_x;
            rider->m_prev_angle.y = angle_y;
            rider->m_prev_angle.z = 0;
        }
    }

    switch (m_load_step) {
        case LOAD_STEP_RISE:
            m_pos.y += FX32_CONST(10);
            if (m_pos.y < m_spawn_pos.y)
                break;
            m_pos.y = m_spawn_pos.y;
            m_load_step++;
            m_timer = 0;
            quake_pos.x = m_pos.x;
            quake_pos.y = m_pos.y;
            quake_pos.z = m_pos.z;
            earthquake(quake_pos, FX32_CONST(500));
            Audio::play_bank3(NCS_SE_SCT_THO_SET1, m_cam_space_pos);
            break;

        case LOAD_STEP_TURN:
            if (m_timer <= CNN_LOAD_DELAY)
                break;
            if (!approach_linear(m_angle.y, m_target_angle_y, CNN_LOAD_TURN_STEP))
                break;
            m_load_step++;
            m_timer = 0;
            Audio::play_bank3(NCS_SE_SCT_THO_SET1_1, m_cam_space_pos);
            break;

        case LOAD_STEP_TILT_UP:
            if (m_timer <= CNN_LOAD_DELAY)
                break;
            if (!approach_linear(m_angle.x, DEG(45), CNN_LOAD_TURN_STEP))
                break;
            if (!player_start_cannon_aim(m_player))
                break;
            Audio::play_bank3(NCS_SE_SCT_THO_SET2, m_cam_space_pos);
            m_timer = 0;
            m_load_step++;
            break;

        case LOAD_STEP_WAIT_FOR_SHOT:
            m_angle.y = get_angle_to_camera(m_player->m_player_no) + DEG(90);
            if (!m_player->is_being_shot_out_of_cannon())
                break;
            m_load_step++;
            m_timer = 0;
            break;

        case LOAD_STEP_LOWER: {
            u8 settled = 0;
            m_pos.y -= FX32_CONST(50);
            if (approach_linear(m_angle.x, 0, CNN_SETTLE_STEP))
                settled++;
            if (approach_linear(m_angle.y, m_home_angle_y, CNN_SETTLE_STEP))
                settled++;
            if (settled != 2)
                break;
            if (m_pos.y > m_spawn_pos.y - FX32_CONST(400))
                break;
            m_state = STATE_WAIT_FOR_RIDER;
            md_cc_ac_c.flags &= ~DCC_DISABLED;
            m_pos.y = m_spawn_pos.y - FX32_CONST(400);
            m_player = 0;
            m_angle.y = m_home_angle_y;
            m_prev_angle.y = m_angle.y;
            break;
        }
    }

    m_timer++;
}

void daCnn_c::update_model()
{
    u16 pitch = m_angle.x;
    s16 yaw = m_angle.y;
    ModelJoint* bones;

    matrix4_x3_from_translation(&m_model.mat4x3, m_pos.x >> 3, m_pos.y >> 3, m_pos.z >> 3);

    bones = m_model.data.bones;

    bones[0].rot_y = yaw;
    bones[1].rot_x = pitch;
    bones[1].trans_x = 0;
    bones[1].trans_y = m_barrel_rest_y + (m_recoil * FX_CosIdx(pitch >> 4)) / 0x1000;
    bones[1].trans_z = (m_recoil * FX_SinIdx(pitch >> 4)) / 0x1000;
}
