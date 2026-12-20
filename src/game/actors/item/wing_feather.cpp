#include "game/game_common.h"
#include "game/game_mode.h"
#include "game/actor/spawn_params.h"
#include "game/actors/item/wing_feather.h"
#include "game/player/player_actor.h"
#include "game/camera/camera.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_query_ground.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/approach.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"

#define ACTOR_PLAYER 191

#define FEATHER_FALL_ACCEL 0x199
#define FEATHER_LIFE_FRAMES 180
#define FEATHER_SWAY_STEP 0x50
#define FEATHER_GROUND_BRAKE 0x555
#define FEATHER_DRIFT_STEP 0x332
#define FEATHER_BLINK_FRAMES 0x2d
#define FEATHER_POS_SHIFT 3
#define FEATHER_SHADOW_ALPHA 0xf
#define FEATHER_SHADOW_SHRINK 0x180

extern ModelFileRef g_feather_model_file;
extern unsigned char g_game_mode;
extern dCamera_c* g_camera;

daFeather_c* da_feather_c_class_init(void)
{
    return new daFeather_c();
}

extern "C" SpawnInfo<daFeather_c> g_profile_feather = {
    da_feather_c_class_init, 0x0159, 0x0159, 0x00000002, 0x00060000, 0x00200000, 0x01000000, 0x01000000,
};

int daFeather_c::init_resources()
{
    BMDFile* bmd;
    int b;

    bmd = dExtSimpleModel_c::load_file(g_feather_model_file);
    if (!m_model.set_file(bmd, 1, 1))
        return 0;
    if (!m_shadow_model.init_cylinder())
        return 0;

    m_vert_accel = -FEATHER_FALL_ACCEL;
    m_terminal_velocity = -FX32_CONST(40);
    md_cc_ac_c.init(this, FX32_CONST(110), FX32_CONST(110), DCC_CHAR_MOVEMENT | DCC_COLLECTABLE, 0);
    update_model_and_shadow();
    m_with_mesh_clsn.init(this, FX32_CONST(40), FX32_CONST(10), 0, 0);

    m_angle.x = DEG(90);
    m_angle.z = -DEG(90);
    b = (g_game_mode == GAME_MODE_VS);
    if (!b) {
        m_angle.y = g_camera->m_angle_y + DEG(90);
    }
    m_life_timer = FEATHER_LIFE_FRAMES;
    m_speed.y = FX32_CONST(3);
    return 1;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

static inline int IsVsMode(void)
{
    return g_game_mode == GAME_MODE_VS;
}

int daFeather_c::behavior()
{
    {
        if (!IsVsMode()) {
            daPly_c* p = closest_player();
            if (p->create_param != PLAYER_CHAR_MARIO || p->is_collecting_cap() != 0) {
                small_poof_dust();
                mark_for_destruction();
                return 1;
            }
        }
    }

    m_particle = ParticleFx::EffectSystem::New(m_particle, PTCL_FEATHER, m_pos.x, m_pos.y, m_pos.z, 0, 0);

    update_pos(0);
    d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);

    if (m_with_mesh_clsn.is_on_ground() != 0) {
        approach_linear2(m_sway_angle, 0, FEATHER_SWAY_STEP);
        approach_linear(m_horz_speed, 0, FEATHER_GROUND_BRAKE);
        if (dec_if_above0_byte(&m_life_timer) == 0) {
            ParticleFx::EffectSystem::new_simple(PTCL_ITEM_VANISH, m_pos.x, m_pos.y, m_pos.z);
            mark_for_destruction();
        }
    } else {
        m_sway_angle += DEG(5.625);
        m_horz_speed = FX_MUL(m_drift_speed, FX_CosIdx((u16)m_sway_angle >> 4));
    }

    approach_linear(m_drift_speed, FX32_CONST(16), FEATHER_DRIFT_STEP);

    m_angle.x = FX_SinIdx((u16)m_sway_angle >> 4) + DEG(90);
    m_angle.z = FX_CosIdx((u16)m_sway_angle >> 4) * 2 - DEG(135);

    {
        if (!IsVsMode()) {
            m_angle.y = g_camera->m_angle_y + DEG(90);
        }
    }

    u32 id = md_cc_ac_c.other_owner;
    if (id != 0) {
        dActor_c* a = dActor_c::find_with_id(id);
        if (a != 0) {
            if (is_player_actor(a)) {
                ((daPly_c*)a)->init_wing_feathers(true);
                ParticleFx::EffectSystem::new_simple(PTCL_ITEM_VANISH, m_pos.x, m_pos.y, m_pos.z);
                mark_for_destruction();
                return 1;
            }
        }
    }

    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    update_model_and_shadow();
    return 1;
}

int daFeather_c::render()
{
    u8 b = m_life_timer;
    if (b < FEATHER_BLINK_FRAMES && (b & 1) != 0)
        return 1;
    m_model.render(0);
    return 1;
}

int daFeather_c::cleanup_resources()
{
    g_feather_model_file.release();
    return 1;
}

void daFeather_c::update_model_and_shadow()
{
    FxVec3 pos;
    FxVec3 v;
    int b;

    vec3_asr(&v, &m_pos, FEATHER_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, v.x, v.y, v.z);
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_angle.y);
    matrix4_x3_apply_in_place_to_rotation_z(&g_scratch_mtx, m_angle.z);
    matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_angle.x);
    m_model.mat4x3 = g_scratch_mtx;

    b = (g_game_mode == GAME_MODE_VS);
    if (b) {
        matrix4_x3_from_rotation_y(&m_shadow_mtx, m_angle.y);
        m_shadow_mtx.t.x = m_pos.x >> 3;
        m_shadow_mtx.t.y = m_pos.y >> 3;
        m_shadow_mtx.t.z = m_pos.z >> 3;
        drop_shadow_rad_height(
                m_shadow_model, m_shadow_mtx, FX32_CONST(150), FX32_CONST(800), FEATHER_SHADOW_ALPHA
        );
        return;
    }

    {
        int height_above_ground;
        int shadow_radius;

        dBgCh_Gnd rg;
        pos.x = m_pos.x;
        pos.y = m_pos.y;
        pos.z = m_pos.z;
        pos.y = pos.y + FX32_CONST(20);
        rg.set_obj_and_pos(pos, this);
        rg.detect_clsn();

        height_above_ground = m_pos.y - rg.clsn_y;
        if (height_above_ground <= FX32_ONE)
            height_above_ground = FX32_ONE;
        shadow_radius = FX32_CONST(150) - FX_MUL(height_above_ground, FEATHER_SHADOW_SHRINK);
        if (shadow_radius < FX32_CONST(10))
            shadow_radius = FX32_CONST(10);

        matrix4_x3_from_rotation_y(&m_shadow_mtx, m_angle.y);
        m_shadow_mtx.t.x = m_pos.x >> 3;
        m_shadow_mtx.t.y = m_pos.y >> 3;
        m_shadow_mtx.t.z = m_pos.z >> 3;
        drop_shadow_rad_height(
                m_shadow_model,
                m_shadow_mtx,
                shadow_radius,
                height_above_ground + FX32_CONST(40),
                FEATHER_SHADOW_ALPHA
        );
    }
}
