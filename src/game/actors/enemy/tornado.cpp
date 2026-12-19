enum DaTorCAssetId {
    ASSET_SAND_TORNADO_BCA = 0x041c,
    ASSET_SAND_TORNADO_BMD = 0x041d
};

#pragma defer_codegen off

#include "game/game_decls.h"
#include "game/actors/enemy/tornado.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/collision/surface_attributes.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "msl/msl_core.h"
#include "audio/sound_ids.h"

#define TOR_SAND_TORNADO_POLYGON_ID 0x15

#define TOR_STATE2_STATE_TIMER_FRAMES_LIMIT 360
#define TOR_STATE1_CHASE_TIMER_FRAMES_LIMIT 900
#define TOR_STATE0_CHASE_TIMER_FRAMES_LIMIT 900
#define TOR_STATE0_STATE_TIMER_FRAMES_LIMIT 60
#define TOR_SPIN_FRAME_SCALE 0x666
#define TOR_SPIN_RADIUS_GAIN 0x4cc
#define TOR_SPIN_HEIGHT_BASE 0x800
#define TOR_SPIN_YAW_STEP 0x2c00
#define TOR_CLSN_RADIUS_PER_SCALE 0x514
#define TOR_CLSN_HEIGHT_PER_SCALE 0xfa0
#define TOR_GROW_FRAMES 60
#define TOR_MATERIAL_POLYGON_ID 0x16
#define TOR_CHASE_RANGE_UNSET 0xff

#define ACTOR_ONIMASU 309

extern BTAFile s_tor_tex_anim;

ModelFileRef g_sand_tornado_model_file(ASSET_SAND_TORNADO_BMD);
AnimationFileRef g_sand_tornado_animation_file(ASSET_SAND_TORNADO_BCA);

daTor_c::~daTor_c()
{ }

void daTor_c::update_spin(s32 scale)
{
    u16 idx = m_spin_phase;
    s16 wave = FX_CosIdx(idx >> 4);
    s32 radius_scale = (wave + FX32_ONE) >> 1;
    s32 frame_scale = FX_MUL(scale, TOR_SPIN_FRAME_SCALE);
    s32 radius = FX_MUL(radius_scale, TOR_SPIN_RADIUS_GAIN);
    radius += FX32_CONST(1.0);
    m_scale.x = FX_MUL(radius, frame_scale);

    u16 idx2 = m_spin_phase;
    s16 wave2 = FX_CosIdx(idx2 >> 4);
    s32 height_scale = ((FX32_ONE - wave2) >> 2) + TOR_SPIN_HEIGHT_BASE;
    m_scale.y = FX_MUL(height_scale, frame_scale);

    m_scale.z = m_scale.x;
    m_spin_phase += DEG(2.8125);
    m_horz_speed = FX32_CONST(14);
    m_angle.y += TOR_SPIN_YAW_STEP;
    md_cc_ac_c.radius = m_scale.x * TOR_CLSN_RADIUS_PER_SCALE;
    md_cc_ac_c.height = m_scale.y * TOR_CLSN_HEIGHT_PER_SCALE;
    m_scale.x <<= 1;
    m_scale.y <<= 2;
    m_scale.z <<= 1;
}

#define TOR_STATE_WAIT 0
#define TOR_STATE_CHASE 1
#define TOR_STATE_VANISH 2

void daTor_c::state2()
{
    s32 scale = (TOR_GROW_FRAMES - m_state_timer) << 12;
    if (scale >= 0) {
        update_spin(scale / TOR_GROW_FRAMES);
        return;
    }
    md_cc_ac_c.flags |= DCC_DISABLED;
    m_caught_actor = 0;

    daPly_c* player = closest_player();
    if (player) {
        dActor_c* actor = (dActor_c*)player;
        if (vec3_horz_dist(&m_home_pos, &actor->m_pos) > FX32_CONST(2500))
            m_state = TOR_STATE_WAIT;
        if (m_state_timer > TOR_STATE2_STATE_TIMER_FRAMES_LIMIT)
            m_state = TOR_STATE_WAIT;
        return;
    }
    m_state = TOR_STATE_WAIT;
}

void daTor_c::state1()
{
    FxVec3 player_pos;
    s16 angle;
    ++m_chase_timer;

    angle = vec3_horz_angle(&m_pos, &m_home_pos);
    m_angle_to_home = angle;

    m_sound_handle
            = Audio::play_long(m_sound_handle, NCS_SEQARC_SCENE, NCS_SE_SCL_SANDSTORM, m_cam_space_pos, 0);
    m_horz_speed = FX32_CONST(20);

    daPly_c* player = closest_player();
    if (player != 0) {
        {
            s32* pos = &((dActor_c*)player)->m_pos.x;
            player_pos.x = pos[0];
            player_pos.y = pos[1];
            player_pos.z = pos[2];
        }

        if (vec3_horz_dist(&m_home_pos, &player_pos) < m_chase_range && m_trigger_count == 0
            && m_chase_timer < TOR_STATE1_CHASE_TIMER_FRAMES_LIMIT) {
            angle = vec3_horz_angle(&m_pos, &player_pos);
            m_angle_to_player = angle;
            approach_linear(m_prev_angle.y, m_angle_to_player, DEG(2.8125));
            if (m_caught_actor != 0 && ((daPly_c*)m_caught_actor)->is_tornado_spinning() != 0)
                ++m_trigger_count;
        } else {
            approach_linear(m_prev_angle.y, m_angle_to_home, DEG(2.8125));
            if (vec3_horz_dist(&m_home_pos, &m_pos) < FX32_CONST(200))
                m_state = TOR_STATE_VANISH;
        }
    } else {
        m_state = TOR_STATE_VANISH;
        return;
    }

    if (vec3_dist(&m_pos, &player_pos) > FX32_CONST(3000)
        || m_chase_timer >= TOR_STATE1_CHASE_TIMER_FRAMES_LIMIT)
        m_state = TOR_STATE_VANISH;

    update_pos(0);
    d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);
    if (m_with_mesh_clsn.is_on_wall() != 0) {
        FxVec3 normal;
        dBgPi* wall = m_with_mesh_clsn.get_wall_result();
        wall->surface.copy_normal_to(normal);
        m_prev_angle.y = CoreLib::atan2(normal.x, normal.z);
    }

    update_spin(DEG(22.5));

    m_particle_handle0
            = ParticleFx::EffectSystem::New(m_particle_handle0, PTCL_TORNADO_A, m_pos.x, m_pos.y, m_pos.z, 0, 0);
    m_particle_handle1
            = ParticleFx::EffectSystem::New(m_particle_handle1, PTCL_TORNADO_B, m_pos.x, m_pos.y, m_pos.z, 0, 0);
}

void daTor_c::state0()
{
    if (m_chase_timer >= TOR_STATE0_CHASE_TIMER_FRAMES_LIMIT) {
        m_pos.x = m_home_pos.x;
        m_pos.y = m_home_pos.y;
        m_pos.z = m_home_pos.z;
    }

    if (m_trigger_count == 0) {
        m_particle_handle1 = 0;
        m_particle_handle0 = m_particle_handle1;
        m_scale.x = 0;
        m_scale.y = 0;
        m_scale.z = 0;
        m_unused_timer = 0;
        if (dist_to_c_player() < FX32_CONST(1500))
            ++m_trigger_count;
        m_state_timer = 0;
        md_cc_ac_c.flags &= ~DCC_DISABLED;
        m_chase_timer = 0;
    } else {
        m_sound_handle = Audio::play_long(
                m_sound_handle, NCS_SEQARC_SCENE, NCS_SE_SCL_SANDSTORM, m_cam_space_pos, 0
        );
        update_spin((m_state_timer << 12) / TOR_GROW_FRAMES);
        if (m_state_timer >= TOR_STATE0_STATE_TIMER_FRAMES_LIMIT)
            m_state = TOR_STATE_CHASE;
    }
}

int daTor_c::cleanup_resources()
{
    g_sand_tornado_model_file.release();
    g_sand_tornado_animation_file.release();
    return 1;
}

int daTor_c::render()
{
    m_texture_transformer.refresh_frame(m_anm_model.data);
    m_anm_model.render(&m_scale);
    return 1;
}

int daTor_c::behavior()
{
    int s = m_state;
    switch (s) {
        case TOR_STATE_WAIT:
            state0();
            break;
        case TOR_STATE_CHASE:
            state1();
            break;
        case TOR_STATE_VANISH:
            state2();
            break;
    }
    ++m_state_timer;
    if (s != m_state) {
        m_state_timer = 0;
        m_trigger_count = 0;
    }
    unsigned int id = md_cc_ac_c.other_owner;
    if (id != 0 && (md_cc_ac_c.hit_flags & DCC_PLAYER) != 0) {
        dActor_c* o = dActor_c::find_with_id(id);
        if (o != 0) {
            dActor_c* closest = closest_with_actor_id(ACTOR_ONIMASU);
            if (closest == 0 || vec3_dist(&o->m_pos, &closest->m_pos) > FX32_CONST(280)) {
                if (((daPly_c*)o)->enter_tornado(this) != 0)
                    m_caught_actor = o;
            }
        }
    }
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    matrix4_x3_from_translation(&m_anm_model.mat4x3, m_pos.x >> 3, m_pos.y >> 3, m_pos.z >> 3);
    m_anm_model.dExtFrameCtrl_c::advance();
    m_texture_transformer.advance();
    return 1;
}

int daTor_c::init_resources()
{
    m_anm_model.set_file(
            dExtSimpleModel_c::load_file(g_sand_tornado_model_file), 1, TOR_SAND_TORNADO_POLYGON_ID
    );
    dExtFrameCtrl_c::load_file(g_sand_tornado_animation_file);
    m_anm_model.set_material_polygon_id_at(TOR_MATERIAL_POLYGON_ID, 1);
    m_anm_model.set_anim((BCAFile*)((void*)g_sand_tornado_animation_file.file_ptr), ANIM_LOOP, FX32_ONE, 0);
    dExtAnmTexSRT_c::prepare(*(BMDFile*)g_sand_tornado_model_file.file_ptr, s_tor_tex_anim);
    m_texture_transformer.set_file(s_tor_tex_anim, ANIM_LOOP, FX32_ONE, 0);
    md_cc_ac_c.init(this, 0, 0, DCC_CHAR_MOVEMENT | DCC_ENEMY, 0);
    m_with_mesh_clsn.init(this, FX32_CONST(80), FX32_CONST(80), 0, 0);

    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;
    m_spin_phase = 0;
    m_state = TOR_STATE_WAIT;
    m_trigger_count = 0;
    m_vert_accel = -FX32_CONST(1.0);
    m_terminal_velocity = -FX32_CONST(30);
    {
        unsigned int t = param1 & TOR_CHASE_RANGE_UNSET;
        if (t == TOR_CHASE_RANGE_UNSET)
            m_chase_range = FX32_CONST(1500);
        else
            m_chase_range = t * FX32_CONST(100);
    }
    m_particle_handle0 = 0;
    m_particle_handle1 = 0;
    return 1;
}

daTor_c* da_tor_c_class_init()
{
    return new daTor_c();
}

u8 s_tor_bss_tail[0x10];
