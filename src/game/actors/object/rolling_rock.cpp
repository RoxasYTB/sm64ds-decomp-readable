enum DaGrockCAssetId {
    ASSET_CV_GORO_ROCK_BMD = 0x05d4
};

#pragma defer_codegen off

#include "game/actor/spawn_params.h"
#include "game/game_decls.h"
#include "game/actors/object/rolling_rock.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/collision/surface_hit.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "msl/msl_core.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/course_random.h"
#include "audio/sound_ids.h"
#include "game/actor/enemy_defeat_ids.h"

#define ACTOR_PLAYER 191
#define ACTOR_GORO_ROCK 221

#define GROCK_STAR_SPAWN_STILL 2
#define GROCK_STAR_SPAWN_ROLLING 4
#define GROCK_STAR_MARKER 2
#define GROCK_POS_SHIFT 3
#define GROCK_SHADOW_ALPHA 0xf
#define GROCK_SINK_DEPTH 0x12c
#define GROCK_SLOPE_PUSH 5
#define GROCK_MAX_SPEED 0x22
#define GROCK_LAUNCH_SPEED 0x1e
#define GROCK_ROLL_PER_SPEED 0x43
#define GROCK_SPAWN_TIME_NEAR 112
#define GROCK_SPAWN_TIME_FAR 224
#define GROCK_SPAWN_YAW_JITTER 0xc00
#define GROCK_STAR_SPAWN_COUNT 5
#define GROCK_PARAM_MASK 0xf

enum {
    GROCK_SPAWNER = 0,
    GROCK_STAR_SPAWNER = 1,
    GROCK_ROLLING = 2,
    GROCK_STAR = 3,
    GROCK_STILL = 4
};

extern void play_bank3_sound_at_position(unsigned int id, const FxVec3* pos);

extern ModelFileRef g_cv_goro_rock_model_file;

daGrock_c::~daGrock_c()
{ }

s32 daGrock_c::on_aimed_at_with_egg()
{
    return 0;
}

void daGrock_c::spawn_star()
{
    if (mStarID == STAR_ID_NONE)
        return;
    if (m_type == GROCK_STILL) {
        untrack_and_spawn_star(m_track_star_id, mStarID, m_pos, GROCK_STAR_SPAWN_STILL);
    } else {
        untrack_and_spawn_star(m_track_star_id, mStarID, m_pos, GROCK_STAR_SPAWN_ROLLING);
    }
}

void daGrock_c::update_model_transform()
{
    FxVec3 shifted;

    vec3_asr(&shifted, &m_pos, GROCK_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, shifted.x, shifted.y, shifted.z);
    m_shadow_mtx = g_scratch_mtx;
    matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    m_model.mat4x3 = g_scratch_mtx;
    drop_shadow_rad_height(
            m_shadow_model, m_shadow_mtx, FX32_CONST(500), FX32_CONST(500), GROCK_SHADOW_ALPHA
    );
}

void daGrock_c::handle_cylinder_hit()
{
    dActor_c* other;
    u32 hit;
    int isPlayer;

    if (md_cc_ac_pos_c.other_owner == 0)
        return;
    other = dActor_c::find_with_id(md_cc_ac_pos_c.other_owner);
    if (other == 0)
        return;

    hit = md_cc_ac_pos_c.hit_flags;
    if ((hit & DCC_MEGA_CHARACTER) != 0) {
        play_bank3_sound_at_position(NCS_SE_SCT_ROCK_BURST, &m_cam_space_pos);
        ((daPly_c*)other)->inc_mega_kill_count();
        triple_poof_dust();
        ParticleFx::EffectSystem::new_simple(PTCL_BIG_STEELIE_BREAK, m_pos.x, m_pos.y, m_pos.z);
        spawn_star();
        mark_for_destruction();
        return;
    }

    isPlayer = (other->actor_id_value == ACTOR_PLAYER);
    if (isPlayer == 0)
        return;
    if (((daPly_c*)other)->m_is_vanish != 0)
        return;

    if ((hit & (DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK)) != 0) {
        if (other->create_param == PLAYER_CHAR_WARIO) {
            play_bank3_sound_at_position(NCS_SE_SCT_ROCK_BURST, &m_cam_space_pos);
            mark_for_destruction();
            triple_poof_dust();
            ParticleFx::EffectSystem::new_simple(PTCL_BIG_STEELIE_BREAK, m_pos.x, m_pos.y, m_pos.z);
            spawn_star();
            return;
        }
        Audio::play_bank0(NCS_SE_PT_ENEMY_HIT, m_cam_space_pos);
        return;
    }

    if (m_type == GROCK_STILL)
        return;
    {
        FxVec3 pos;
        pos.x = m_pos.x;
        pos.y = m_pos.y;
        pos.z = m_pos.z;
        ((daPly_c*)other)->hurt(pos, 3, FX32_CONST(12), 1, 0, 1);
    }
}

void daGrock_c::handle_mesh_collision()
{
    FxVec3 normal;
    FxVec3 pos;
    FxVec3 wall_normal;
    dBgPi* hit;

    d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);
    if (m_with_mesh_clsn.is_on_ground() != 0) {
        hit = m_with_mesh_clsn.get_floor_result();
        hit->surface.copy_normal_to(normal);

        pos = m_pos;
        pos.x -= normal.x * GROCK_SINK_DEPTH;
        pos.y -= normal.y * GROCK_SINK_DEPTH;
        pos.z -= normal.z * GROCK_SINK_DEPTH;

        if (m_with_mesh_clsn.just_hit_ground() != 0) {
            if (m_speed.y < (m_vert_accel << 1) && normal.y >= FX32_CONST(0.75))
                m_speed.y = -m_speed.y * 6 / 10;
            pos.y += FX32_CONST(60);
            ParticleFx::EffectSystem::new_simple(PTCL_BIG_STEELIE_BOUNCE, pos.x, pos.y, pos.z);
            play_bank3_sound_at(NCS_SE_SCT_ROCKBOUND, &m_cam_space_pos);
        } else {
            m_dust_particle_id = ParticleFx::EffectSystem::New(
                    m_dust_particle_id, PTCL_BIG_STEELIE_ROLL_DUST, pos.x, pos.y, pos.z, 0, 0
            );
            m_roll_sound_id = Audio::play_long(
                    m_roll_sound_id, NCS_SEQARC_SCENE, NCS_SE_SCL_ROCKROLL, m_cam_space_pos, 0
            );
        }
        m_speed.x += normal.x * GROCK_SLOPE_PUSH;
        m_speed.z += normal.z * GROCK_SLOPE_PUSH;
        m_horz_speed = vec3_horz_len(&m_speed);
        m_prev_angle.y = CoreLib::atan2(m_speed.x, m_speed.z);
        if (m_horz_speed >= FX32_CONST(34)) {
            m_horz_speed = FX32_CONST(34);
            m_speed.x = FX_SinIdx((u16)m_prev_angle.y >> 4) * GROCK_MAX_SPEED;
            m_speed.z = FX_CosIdx((u16)m_prev_angle.y >> 4) * GROCK_MAX_SPEED;
        }
    }

    if (m_with_mesh_clsn.is_on_wall() == 0)
        return;

    hit = m_with_mesh_clsn.get_wall_result();
    hit->surface.copy_normal_to(wall_normal);
    {
        short wall_angle = CoreLib::atan2(wall_normal.x, wall_normal.z);
        if (get_subtraction(m_prev_angle.y, wall_angle) <= DEG(22.5))
            return;
        m_prev_angle.y = reflect_angle(wall_normal.x, wall_normal.z, m_prev_angle.y);
        update_pos_with_horz_speed_and_ang();
    }
}

void daGrock_c::apply_gravity_and_move()
{
    int sum = m_speed.y + m_vert_accel;
    int clamped = m_terminal_velocity;

    if (sum >= clamped)
        clamped = sum;
    m_speed.y = clamped;
    VEC_Add(&m_pos, &m_speed, &m_pos);
}

int daGrock_c::cleanup_resources()
{
    g_cv_goro_rock_model_file.release();
    return 1;
}

int daGrock_c::render()
{
    if (m_type >= GROCK_ROLLING)
        m_model.render(0);
    return 1;
}

int daGrock_c::behavior()
{
    if (m_type >= GROCK_ROLLING) {
        make_vanish_luigi_work_by_ptr(&md_cc_ac_pos_c);
        handle_cylinder_hit();
        if (m_death_state == ENEMY_DEATH_INVINCIBLE_CHAR)
            return 1;

        if (m_type != GROCK_STILL) {
            s16* roll;

            apply_gravity_and_move();
            roll = &m_angle.x;
            *roll = (s16)(*roll + (m_horz_speed >> 12) * GROCK_ROLL_PER_SPEED);
            m_angle.y = m_prev_angle.y;
            handle_mesh_collision();
        }
        update_model_transform();
        md_cc_ac_pos_c.clear();

        if (m_pos.z >= -FX32_CONST(6100)) {
            FxVec3 offset;
            offset.x = 0;
            offset.y = -FX32_CONST(325);
            offset.z = 0;
            md_cc_ac_pos_c.set_pos_relative_to_actor(offset);
        } else {
            FxVec3 offset;
            offset.x = 0;
            offset.y = -FX32_CONST(225);
            offset.z = 0;
            md_cc_ac_pos_c.set_pos_relative_to_actor(offset);
        }
        md_cc_ac_pos_c.dCc_c::refresh_frame();

        if (m_type != GROCK_STILL) {
            if (m_pos.y < -FX32_CONST(1000)) {
                daGrock_c* spawner;

                mark_for_destruction();
                if (m_spawner_id != 0) {
                    spawner = (daGrock_c*)dActor_c::find_with_id(m_spawner_id);
                    if (spawner)
                        spawner->m_star_rock_out = 0;
                }
                untrack_star(m_track_star_id);
                triple_poof_dust();
                ParticleFx::EffectSystem::new_simple(PTCL_BIG_STEELIE_BREAK, m_pos.x, m_pos.y, m_pos.z);
                play_bank3_sound_at_position(NCS_SE_SCT_ROCK_BURST, &m_cam_space_pos);
            }
        }
    } else {
        int dist = dist_to_c_player();
        if (dist > FX32_CONST(1500)) {
            u32 threshold = (dist < FX32_CONST(6000)) ? GROCK_SPAWN_TIME_NEAR : GROCK_SPAWN_TIME_FAR;
            if (m_state_timer >= threshold) {
                u32 rnd;

                m_spawn_count++;
                m_state_timer = 0;
                Vector316 rot = m_prev_angle;
                rnd = random_int_internal(&g_actor_rng.value);
                rot.y = rot.y + (rnd >> 16) % GROCK_SPAWN_YAW_JITTER;
                if (m_type == GROCK_STAR_SPAWNER && m_spawn_count >= GROCK_STAR_SPAWN_COUNT
                    && m_star_rock_out == 0) {
                    daGrock_c* child;

                    m_star_rock_out = 1;
                    child = (daGrock_c*)dActor_c::spawn(
                            ACTOR_GORO_ROCK, (mStarID << 8) | GROCK_STAR, m_pos, &rot, m_area_id, -1
                    );
                    m_spawn_count = 0;
                    if (child)
                        child->m_spawner_id = unique_id;
                } else {
                    dActor_c::spawn(ACTOR_GORO_ROCK, GROCK_ROLLING, m_pos, &rot, m_area_id, -1);
                }
            }
        }
        m_state_timer++;
    }
    return 1;
}

int daGrock_c::init_resources()
{
    m_type = (u8)(create_param & GROCK_PARAM_MASK);
    mStarID = STAR_ID_NONE;
    m_track_star_id = -1;
    m_spawn_count = 0;

    dExtSimpleModel_c::load_file(g_cv_goro_rock_model_file);

    if (m_type >= GROCK_ROLLING) {
        if (m_model.set_file((BMDFile*)g_cv_goro_rock_model_file.file_ptr, 1, 1) == 0)
            return 0;
        if (m_shadow_model.init_cylinder() == 0)
            return 0;

        m_with_mesh_clsn.init(this, FX32_CONST(300), 0, 0, 0);
        m_with_mesh_clsn.set_lim_mov_flag();
        m_roll_sound_id = 0;

        if (m_type == GROCK_STILL) {
            FxVec3 offset;
            mStarID = (u8)((create_param >> 8) & GROCK_PARAM_MASK);
            offset.x = 0;
            offset.y = 0;
            offset.z = 0;
            md_cc_ac_pos_c.init(
                    this,
                    offset,
                    FX32_CONST(270),
                    FX32_CONST(550),
                    DCC_CHAR_PROJECTILE | DCC_ENEMY,
                    DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK
            );
        } else {
            FxVec3 offset;
            offset.x = 0;
            offset.y = 0;
            offset.z = 0;
            md_cc_ac_pos_c.init(
                    this,
                    offset,
                    FX32_CONST(243),
                    FX32_CONST(550),
                    DCC_CHAR_PROJECTILE | DCC_ENEMY,
                    DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK
            );

            if (m_type == GROCK_STAR)
                mStarID = (u8)((create_param >> 8) & GROCK_PARAM_MASK);
            m_vert_accel = -FX32_CONST(4);
            m_terminal_velocity = -FX32_CONST(40);
            m_horz_speed = FX32_CONST(30);
            m_speed.x = FX_SinIdx((u16)m_prev_angle.y >> 4) * GROCK_LAUNCH_SPEED;
            m_speed.z = FX_CosIdx((u16)m_prev_angle.y >> 4) * GROCK_LAUNCH_SPEED;
        }
    } else if (m_type == GROCK_STAR_SPAWNER) {
        mStarID = (u8)((create_param >> 8) & GROCK_PARAM_MASK);
    }

    if (m_type != GROCK_STAR_SPAWNER && mStarID != STAR_ID_NONE)
        m_track_star_id = track_star(mStarID, GROCK_STAR_MARKER);
    m_dust_particle_id = 0;
    m_death_state = ENEMY_DEATH_NONE;
    m_spawner_id = 0;
    m_star_rock_out = 0;
    return 1;
}

daGrock_c* da_grock_c_class_init()
{
    return new daGrock_c();
}

ModelFileRef g_cv_goro_rock_model_file(ASSET_CV_GORO_ROCK_BMD);

extern "C" SpawnInfo<daGrock_c> g_profile_goro_rock
        = { da_grock_c_class_init, 221, 70, 0x00000002, 0x00000000, 0x0012c000, 0x017d0000, 0x017d0000 };
