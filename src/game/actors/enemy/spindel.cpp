enum DaDgrCAssetId {
    ASSET_DONGURU_BMD = 0x02da,
    ASSET_DONGURU_KCL = 0x02db
};

#include "engine/collision/surface_params.h"
#include "game/game_common.h"
#include "game/actor/spawn_params.h"
#include "game/actors/enemy/spindel.h"
#include "engine/file/shared_file_ref.h"
#include "engine/particle/particle_engine.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"

enum {
    YOSHI_EGG_ACTOR_ID = 9,
    HOLD_FRAMES = 32,
    ROLL_STAGES = 20,
    GRIND_SOUND = 0x65,
    DUST_EFFECT = 0x2d,
    QUAKE_MAGNITUDE = 0x3e8000,
    DUST_REACH = 100,
    BOB_SCALE = 23,
    DUST_DROP = 0xb9000,
    ROLL_Z_STEP = 0x14000,
    ROLL_ANGLE_STEP = 0x400,
    GRIND_ANGLE_MASK = 0x1fff,
    GRIND_WINDOW = 0x320
};

extern ModelFileRef g_donguru_model_file;
extern CollisionFileRef g_donguru_collision_file;

extern CLPSBlock s_dgr_clps;

void play_bank3_sound_at_position(unsigned int, const FxVec3*);

daDgr_c* da_dgr_c_class_init()
{
    return new daDgr_c();
}

extern "C" SpawnInfo<daDgr_c> g_profile_donguru = {
    da_dgr_c_class_init, 0x00a3, 0x0049, 0x12000002, 0, 0x00320000, 0x02000000, 0x02000000,
};

s32 daDgr_c::init_resources()
{
    update_model_matrix();
    update_clsn_matrix();
    {
        BMDFile* bmd = dExtSimpleModel_c::load_file(g_donguru_model_file);
        m_model.set_file(bmd, 1, -1);
    }
    {
        KCLFile* kcl = dBgW_Kc::load_file(g_donguru_collision_file);
        m_mesh_collider.set_file(kcl, m_clsn_mat, FX32_CONST(1.0), m_angle.y, s_dgr_clps);
    }
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_and_angs);
    m_angle.y = 0;
    m_base_pos_y = m_pos.y;
    m_angle_x_speed = 0;
    m_phase_timer = 0;
    m_roll_stage = 0;
    m_roll_dir = 0;
    m_dust_particle2 = 0;
    m_dust_particle1 = m_dust_particle2;
    return 1;
}

s32 daDgr_c::behavior()
{
    FxVec3 dust_pos;
    FxVec3 quake_pos;
    s32 speed_divisor;
    s32 roll_frames;

    if (m_roll_stage == -1) {
        if (m_phase_timer == HOLD_FRAMES) {
            m_roll_stage = 0;
            m_phase_timer = 0;
        } else {
            m_phase_timer++;
            m_speed.z = 0;
            m_angle_x_speed = 0;
            update_model_matrix();
            if (is_clsn_in_range(0, 0))
                update_clsn_matrix();
            return 1;
        }
    }

    speed_divisor = 10 - m_roll_stage;
    if (speed_divisor < 0)
        speed_divisor *= -1;
    speed_divisor = speed_divisor - 6;
    if (speed_divisor < 0)
        speed_divisor = 0;

    if (m_phase_timer == speed_divisor + 8) {
        m_phase_timer = 0;
        m_roll_stage++;
        if (m_roll_stage == ROLL_STAGES) {
            m_roll_dir ^= 1;
            m_roll_stage = -1;
        }
    }

    if ((u32)(speed_divisor - 3) <= 1u)
        speed_divisor = 4;
    else if ((u32)(speed_divisor - 1) <= 1u)
        speed_divisor = 2;
    else if (speed_divisor == 0)
        speed_divisor = 1;

    roll_frames = speed_divisor << 3;

    if (m_phase_timer < roll_frames) {
        if (m_roll_dir == 0) {
            m_speed.z = ROLL_Z_STEP / speed_divisor;
            m_angle_x_speed = (s16)(ROLL_ANGLE_STEP / speed_divisor);
        } else {
            m_speed.z = (-ROLL_Z_STEP) / speed_divisor;
            m_angle_x_speed = (s16)((-ROLL_ANGLE_STEP) / speed_divisor);
        }

        m_pos.z += m_speed.z;
        m_angle.x += m_angle_x_speed;
        if ((m_angle.x & GRIND_ANGLE_MASK) < GRIND_WINDOW && m_angle_x_speed != 0)
            play_bank3_sound_at_position(GRIND_SOUND, &m_cam_space_pos);

        {
            s32 bob = FX_SinIdx((u16)(s16)(m_angle.x << 2) >> 4) * BOB_SCALE;
            if (bob < 0)
                bob *= -1;
            m_pos.y = m_base_pos_y + bob;
        }

        if (m_phase_timer == roll_frames - 1) {
            quake_pos = m_pos;
            earthquake(quake_pos, QUAKE_MAGNITUDE);
        }

        dust_pos = m_pos;
        {
            s32 along;
            s32 across;
            across = FX_CosIdx((u16)m_angle.y >> 4);
            dust_pos.x = across * DUST_REACH + m_pos.x;
            dust_pos.y = m_base_pos_y - DUST_DROP;
            along = FX_SinIdx((u16)m_angle.y >> 4);
            dust_pos.z = along * DUST_REACH + m_pos.z;
            m_dust_particle1 = ParticleFx::EffectSystem::New(
                    m_dust_particle1,
                    DUST_EFFECT,
                    dust_pos.x,
                    dust_pos.y,
                    dust_pos.z,
                    (const Vector316f*)((void*)0),
                    (dPa_c::level_c::callback_c*)((void*)0)
            );
        }
        {
            s32 along;
            s32 across;
            across = FX_CosIdx((u16)m_angle.y >> 4);
            dust_pos.x = m_pos.x - across * DUST_REACH;
            along = FX_SinIdx((u16)m_angle.y >> 4);
            dust_pos.z = m_pos.z - along * DUST_REACH;
            m_dust_particle2 = ParticleFx::EffectSystem::New(
                    m_dust_particle2,
                    DUST_EFFECT,
                    dust_pos.x,
                    dust_pos.y,
                    dust_pos.z,
                    (const Vector316f*)((void*)0),
                    (dPa_c::level_c::callback_c*)((void*)0)
            );
        }
    }

    update_model_matrix();
    if (is_clsn_in_range(0, 0) || enable_clsn_near_egg())
        update_clsn_matrix();

    m_phase_timer++;
    return 1;
}

s32 daDgr_c::render()
{
    m_model.render(0);
    return 1;
}

s32 daDgr_c::cleanup_resources()
{
    g_donguru_model_file.release();
    g_donguru_collision_file.release();
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    return 1;
}

void daDgr_c::update_model_matrix()
{
    matrix4_x3_from_rotation_x(&m_model.mat4x3, m_angle.x);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
}

void daDgr_c::update_clsn_matrix()
{
    m_clsn_mat = m_model.mat4x3;
    m_clsn_mat.t.x = m_pos.x;
    m_clsn_mat.t.y = m_pos.y;
    m_clsn_mat.t.z = m_pos.z;
    m_mesh_collider.transform(m_clsn_mat, m_angle.y);
}

int daDgr_c::enable_clsn_near_egg()
{
    dActor_c* egg = closest_with_actor_id(YOSHI_EGG_ACTOR_ID);
    if (egg != 0) {
        FxVec3 aim_pos = m_pos;
        aim_pos.y += on_aimed_at_with_egg();
        if (vec3_dist(&m_pos, &egg->m_pos) < (m_clip_radius << 3)) {
            if (!m_mesh_collider.is_enabled()) {
                m_mesh_collider.enable_for(this);
                return 1;
            }
        }
    }
    return 0;
}

ModelFileRef g_donguru_model_file(ASSET_DONGURU_BMD);
CollisionFileRef g_donguru_collision_file(ASSET_DONGURU_KCL);
