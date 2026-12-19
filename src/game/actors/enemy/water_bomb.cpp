#define WBM_VARIANT_DROPPER 0
#define WBM_VARIANT_BOMB 1
#define WBM_VARIANT_FRAGMENT 2
#define WBM_VARIANT_RISING 3
#define WBM_STATE_DROP 0
#define WBM_STATE_FALL 1
#define WBM_STATE_BOUNCE 2
#define WBM_VARIANT_MASK 0xf
#define WBM_POLYGON_ID 0x16
#define WBM_DROP_HEIGHT FX32_CONST(1152)
#define WBM_LEAD_UNITS_PER_SPEED 0x1c
#define WBM_LEAD_BASE 0x64
#define WBM_DROP_COOLDOWN_FRAMES 150
#define WBM_NUM_BOUNCES 3
#define WBM_SQUASH_BURST FX32_CONST(0.0625)
#define WBM_SQUASH_BOUNCE FX32_CONST(0.1875)
#define WBM_SQUASH_DAMPING FX32_CONST(0.6875)
#define WBM_STRETCH_GROWTH FX32_CONST(1.25)
#define WBM_BOUNCE_BASE_SPEED FX32_CONST(48)
#define WBM_NUM_FRAGMENTS 5
#define WBM_SHADOW_RADIUS 0xa0
#define WBM_SHADOW_ALPHA 6

enum DaWbmCAssetId {
    ASSET_WATER_BOMB_BMD = 0x042c
};

#include "game/game_common.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "game/actors/enemy/water_bomb.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "nitro/fx/fx_types.h"
#include "game/actors/enemy/water_bomb_carry.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_coprocessor.h"
#include "audio/sound_ids.h"

typedef void (daWbm_c::*MachineState)();

enum {
    ACTOR_PLAYER = 191,
    ACTOR_BOMBHEI = 206,
    ACTOR_WATERBOMB = 208
};

extern const WaterBombCarryOffset s_wbm_carry_offsets[4] = {
    { 0x00028000, 0x00000000, 0x0002d000 },
    { 0x00028000, 0x00000000, 0x00046000 },
    { 0x00030000, 0x00010000, 0x00000000 },
    { 0x00030000, 0x00000000, 0x0003c000 },
};

extern "C" {
extern ModelFileRef g_abuku_model_file;
extern const u16 s_burst_fragment_angles[6] = { 0x0000, 0x3000, 0x6000, 0x9000, 0xc000, 0x0000 };
}

ModelFileRef g_water_bomb_model_file(ASSET_WATER_BOMB_BMD);

extern MachineState s_wbm_state_drop_pmf;
extern MachineState s_wbm_state_fall_pmf;
extern MachineState s_wbm_state_bounce_pmf;

MachineState s_wbm_states[3] = {
    s_wbm_state_drop_pmf,
    s_wbm_state_fall_pmf,
    s_wbm_state_bounce_pmf,
};

int* da_wbm_c_class_init(void)
{
    return (int*)new daWbm_c;
}

int daWbm_c::init_resources()
{
    BMDFile* bmd;

    m_variant = param1 & WBM_VARIANT_MASK;

    if (m_variant == WBM_VARIANT_FRAGMENT) {
        bmd = dExtSimpleModel_c::load_file(g_abuku_model_file);
        if (m_model.set_file(bmd, 1, WBM_POLYGON_ID) == 0)
            return 0;
    } else {
        dExtSimpleModel_c::load_file(g_abuku_model_file);
        bmd = dExtSimpleModel_c::load_file(g_water_bomb_model_file);
        if (m_model.set_file(bmd, 1, WBM_POLYGON_ID) == 0)
            return 0;
    }

    if (m_shadow_model.init_cylinder() == 0)
        return 0;

    if (m_variant == WBM_VARIANT_DROPPER)
        m_state = WBM_STATE_DROP;
    else
        m_state = WBM_STATE_FALL;

    if (m_variant != WBM_VARIANT_DROPPER) {
        if (m_variant == WBM_VARIANT_FRAGMENT) {
            m_scale.x = FX32_CONST(0.5);
            m_scale.y = FX32_CONST(0.5);
            m_scale.z = FX32_CONST(0.5);
            md_cc_ac_c.init(this, FX32_CONST(20), FX32_CONST(40), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0);
            m_with_mesh_clsn.init(this, FX32_CONST(30), FX32_CONST(30), 0, 0);
        } else {
            m_scale.x = FX32_ONE;
            m_scale.y = FX32_ONE;
            m_scale.z = FX32_ONE;
            md_cc_ac_c.init(
                    this, FX32_CONST(40), FX32_CONST(80), DCC_CHAR_PROJECTILE | DCC_EXPLOSION | DCC_ENEMY, 0
            );
            m_with_mesh_clsn.init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);
        }
    }

    m_state_timer = 0;
    m_bounce_count = 0;
    m_unused_value = 0;
    m_spawn_pos.x = m_pos.x;
    m_spawn_pos.y = m_pos.y;
    m_spawn_pos.z = m_pos.z;

    if ((unsigned int)(m_variant - WBM_VARIANT_BOMB) <= 1) {
        m_vert_accel = -FX32_CONST(3);
        m_terminal_velocity = -FX32_CONST(80);
    }

    return 1;
}

int daWbm_c::behavior()
{
    if (check_burst_hit()) {
        update_model_and_shadow();
        md_cc_ac_c.clear();
        return 1;
    }

    (this->*s_wbm_states[m_state])();

    if (m_variant != WBM_VARIANT_DROPPER) {
        update_pos(&md_cc_ac_c);
        update_wm_clsn(m_with_mesh_clsn, 0);
        if (m_with_mesh_clsn.is_on_wall()) {
            if (m_variant == WBM_VARIANT_BOMB)
                burst();
            else
                mark_for_destruction();
            return 0;
        }
        update_model_and_shadow();
        md_cc_ac_c.clear();
        md_cc_ac_c.refresh_frame();
    } else {
        dec_if_above0_short(&m_state_timer);
    }
    return 1;
}

int daWbm_c::render()
{
    if (m_variant != WBM_VARIANT_DROPPER) {
        m_model.render(&m_scale);
    }
    return 1;
}

int daWbm_c::cleanup_resources()
{
    if (m_variant == WBM_VARIANT_FRAGMENT) {
        g_abuku_model_file.release();
    } else {
        g_abuku_model_file.release();
        g_water_bomb_model_file.release();
    }
    return 1;
}

void daWbm_c::state_fall()
{
    if (m_variant != WBM_VARIANT_RISING) {
        if (m_with_mesh_clsn.is_on_ground() == 0)
            return;
        if (m_variant == WBM_VARIANT_BOMB) {
            m_state = WBM_STATE_BOUNCE;
            Land();
            state_bounce();
            return;
        }
        mark_for_destruction();
        return;
    }
    if (m_pos.y < FX32_CONST(6144))
        return;
    mark_for_destruction();
}

void daWbm_c::state_drop()
{
    FxVec3 spawn_pos;
    daPly_c* player;
    s32 angle;
    s32 speed;
    u32 uangle;
    int lead;
    int angle_idx;
    s16 sine, cosine;
    int x, y, z;
    int player_y, bomb_y;

    if (m_state_timer != 0)
        return;
    player = closest_player();
    if (player == 0)
        return;
    {
        const FxVec3& pos = player->m_pos;
        spawn_pos.x = pos.x;
        spawn_pos.y = pos.y;
        spawn_pos.z = pos.z;
    }
    if (vec3_horz_dist(&spawn_pos, &m_pos) > FX32_CONST(1500))
        return;
    player_y = spawn_pos.y;
    bomb_y = m_pos.y;
    if (player_y > bomb_y)
        return;

    angle = player->m_prev_angle.y;
    speed = player->m_horz_speed;
    y = player_y + WBM_DROP_HEIGHT;
    uangle = (u32)(angle << 16) >> 16;
    angle_idx = (int)uangle >> 4;
    lead = speed >> 12;
    lead = lead * WBM_LEAD_UNITS_PER_SPEED;
    sine = FX_SinIdx(angle_idx);
    cosine = FX_CosIdx(angle_idx);
    lead = lead + WBM_LEAD_BASE;
    x = lead * sine + spawn_pos.x;
    spawn_pos.y = y;
    spawn_pos.x = x;
    z = lead * cosine + spawn_pos.z;
    spawn_pos.z = z;
    dActor_c::spawn(ACTOR_WATERBOMB, WBM_VARIANT_BOMB, spawn_pos, 0, m_area_id, -1)->m_horz_speed = 0;
    m_state_timer = WBM_DROP_COOLDOWN_FRAMES;
    play_bank3_sound_at(NCS_SE_SCT_WAT_FALL, &m_cam_space_pos);
}

void daWbm_c::state_bounce()
{
    int state = m_bounce_phase;
    if (state == 0) {
        if (m_bounce_count >= WBM_NUM_BOUNCES) {
            if (approach_linear(m_squash_scale, WBM_SQUASH_BURST, m_squash_speed) != 0) {
                burst();
                return;
            }
        } else {
            if (approach_linear(m_squash_scale, WBM_SQUASH_BOUNCE, m_squash_speed) != 0)
                m_bounce_phase++;
        }
        m_squash_speed = FX_Div(FX_MUL(m_squash_speed, WBM_SQUASH_DAMPING), FX32_ONE);
        m_scale.y = m_squash_scale;
        m_scale.z = FX32_CONST(2) - m_scale.y;
        m_scale.x = m_scale.z;
    } else if (state == 1) {
        int approach = approach_linear(m_squash_scale, FX32_ONE, m_squash_speed);
        if (approach != 0) {
            daPly_c* player;
            m_bounce_phase++;
            m_speed.y = (m_bounce_count << 13) + WBM_BOUNCE_BASE_SPEED;
            m_horz_speed = FX32_CONST(6);
            player = closest_player();
            if (player != 0) {
                m_prev_angle.y = vec3_horz_angle(&m_pos, &player->m_pos);
            } else {
                burst();
                return;
            }
        }
        m_squash_speed = FX_Div(FX_MUL(m_squash_speed, WBM_STRETCH_GROWTH), FX32_ONE);
        m_scale.y = m_squash_scale;
        m_scale.z = FX32_CONST(2) - m_scale.y;
        m_scale.x = m_scale.z;
    } else {
        if (m_speed.y >= 0) {
            m_scale.x = FX32_CONST(0.9375);
            m_scale.y = FX32_CONST(1.125);
            m_scale.z = FX32_CONST(0.9375);
        } else {
            m_state = WBM_STATE_FALL;
            m_scale.x = FX32_ONE;
            m_scale.y = FX32_ONE;
            m_scale.z = FX32_ONE;
        }
    }
}

int daWbm_c::check_burst_hit()
{
    FxVec3 pos;
    u32 otherID = md_cc_ac_c.other_owner;
    if (otherID != 0) {
        daPly_c* other = static_cast<daPly_c*>(dActor_c::find_with_id(otherID));
        if (other != 0) {
            u16 actor_id_value = other->actor_id_value;

            int cmp = actor_id_value == ACTOR_PLAYER;
            if (cmp) {
                pos.x = m_pos.x;
                pos.y = m_pos.y;
                pos.z = m_pos.z;
                other->hurt(pos, 1, FX32_CONST(12), 1, 0, 1);
                if (m_variant == WBM_VARIANT_BOMB) {
                    ParticleFx::EffectSystem::new_simple(PTCL_WATER_BOMB_BURST_A, m_pos.x, m_pos.y, m_pos.z);
                    ParticleFx::EffectSystem::new_simple(PTCL_WATER_BOMB_BURST_B, m_pos.x, m_pos.y, m_pos.z);
                    burst();
                    return 1;
                }
            } else {
                cmp = actor_id_value == ACTOR_BOMBHEI;
                if (cmp) {
                    if (m_variant == WBM_VARIANT_BOMB) {
                        burst();
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

void daWbm_c::burst()
{
    int i;
    for (i = 0; i < WBM_NUM_FRAGMENTS; i++) {
        dActor_c* frag = dActor_c::spawn(
                ACTOR_WATERBOMB, WBM_VARIANT_FRAGMENT, m_pos, (const Vector316*)0, m_area_id, -1
        );
        frag->m_speed.x = 0;
        frag->m_speed.y = FX32_CONST(20);
        frag->m_speed.z = 0;
        frag->m_horz_speed = FX32_CONST(20);
        frag->m_prev_angle.x = 0;
        frag->m_prev_angle.y = s_burst_fragment_angles[i];
        frag->m_prev_angle.z = 0;
    }
    play_bank3_sound_at(NCS_SE_SCT_WAT_SPLASH, &m_cam_space_pos);
    mark_for_destruction();
}

void daWbm_c::update_model_and_shadow()
{
    FxVec3 shadow_pos;
    vec3_asr(&shadow_pos, &m_pos, 3);
    matrix4_x3_from_translation(&g_scratch_mtx, shadow_pos.x, shadow_pos.y, shadow_pos.z);
    m_shadow_mat = g_scratch_mtx;
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_angle.y);
    m_model.mat4x3 = g_scratch_mtx;
    drop_shadow_rad_height(
            m_shadow_model, m_shadow_mat, m_scale.x * WBM_SHADOW_RADIUS, FX32_CONST(1000), WBM_SHADOW_ALPHA
    );
}

void daWbm_c::Land()
{
    m_squash_speed = FX32_CONST(0.375);
    m_squash_scale = m_scale.y;
    m_bounce_count++;
    m_unused_value = 0;
    m_speed.y = 0;
    m_horz_speed = 0;
    m_bounce_phase = 0;
    play_bank3_sound_at(NCS_SE_SCT_WAT_BOUND, &m_cam_space_pos);
}

u8 s_wbm_bss_tail[0x18];
