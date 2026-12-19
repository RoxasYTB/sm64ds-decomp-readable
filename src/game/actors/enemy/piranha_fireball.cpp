#pragma defer_codegen off

#include "game/game_common.h"
#include "game/actor/spawn_params.h"
#include "game/player/player_actor.h"
#include "engine/save/save_file.h"
#include "audio/sound_player.h"
#include "game/actors/enemy/piranha_fireball.h"
#include "game/actors/boss/bowser.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"
#include "game/actor/enemy_defeat_ids.h"

enum {
    ACTOR_FPAKUN_BALL = 254,
    ACTOR_KOOPA = 279,
    ACTOR_OBJ_MARIO_CAP = 269,
    ACTOR_COIN = 288,
    ACTOR_PLAYER = 191
};

enum { MFLAG_YOSHI_MOUTH_A = 0x20000, MFLAG_YOSHI_MOUTH_B = 0x40000 };

enum { VARIANT_DROPS_ITEM = 0, VARIANT_KEEPS_HEADING = 3, VARIANT_COIN_DROP = 4 };

enum { HIT_MEGA_CHARACTER = 0x10 };

#define FPKN_DROP_ROLLS 10
#define FPKN_DROP_THRESHOLD 4
#define FPKN_NUM_CAP_CHARS 3
#define FPKN_CAP_SPAWN_KIND 0xb
#define FPKN_POS_SHIFT 3
#define FPKN_SHADOW_ALPHA 0xf
#define FPKN_KILL_MODE 2
#define FPKN_KILL_RESULT_HIT 2
#define FPKN_BALL_CLEAR_FLAGS 0x10000001
#define FPKN_DEATH_FRAMES 30
#define FPKN_ACCEL_STEP 0x999
#define FPKN_TURN_STEP 0x200
#define FPKN_VARIANT_MASK 7

const s32 s_trail_particle_by_variant[5] = {0xa0, 0x105, 0x7f, 0xa0, 0xaf};
const s32 s_trail_height_by_variant[5] = {0x78000, 0x46000, 0x82000, 0x78000, 0x6e000};
const s32 s_spark_particle_by_variant[5] = {0xa1, 0x106, 0x80, 0xa1, 0xb0};

void play_bank3_sound_at_position(unsigned int, const Vector3 *);

daFPknBall_c::~daFPknBall_c() {}

void daFPknBall_c::try_drop_coin() {
    dActor_c *coin;
    if (((unsigned int)random_int_internal(&g_actor_rng.value) >> 0x10) % FPKN_DROP_ROLLS >= FPKN_DROP_THRESHOLD)
        return;
    coin = dActor_c::spawn(ACTOR_COIN, 0, m_pos, 0, m_area_id, -1);
    if (coin != 0) {
        coin->m_speed.x = 0;
        coin->m_speed.y = 0;
        coin->m_speed.z = 0;
    }
}

void daFPknBall_c::try_drop_item() {
    u8 roll = (((u32)random_int_internal(&g_actor_rng.value) >> 0x10) % FPKN_DROP_ROLLS);
    if (roll >= FPKN_DROP_THRESHOLD) {
        if (closest_with_actor_id(ACTOR_FPAKUN_BALL) != 0)
            return;
    }
    {
        daPly_c *player = closest_player();
        daKpa_c *koopa;
        if (player != 0 && player->param1 == PLAYER_CHAR_YOSHI &&
            (koopa = (daKpa_c *)dActor_c::find_with_actor_id(ACTOR_KOOPA, 0)) != 0 &&
            koopa->m_cap_actor_alive == 0) {
            int c;
            int idx;
            int unlocked = 0;
            for (c = 0; c < FPKN_NUM_CAP_CHARS; c++) {
                if (SaveData::is_character_unlocked(c) != 0) {
                    unlocked = (unlocked | (1 << c)) & 0xff;
                }
            }
            do {
                idx = ((u32)random_int_internal(&g_actor_rng.value) >> 0x10) % FPKN_NUM_CAP_CHARS;
            } while ((unlocked & (1 << idx)) == 0);
            if (dActor_c::spawn(ACTOR_OBJ_MARIO_CAP, (idx << 8) | FPKN_CAP_SPAWN_KIND, m_pos, &m_angle, m_area_id,
                                -1) != 0) {
                koopa->m_cap_actor_alive = 1;
                return;
            }
        }
    }
    if (roll >= FPKN_DROP_THRESHOLD)
        return;
    {
        dActor_c *coin = dActor_c::spawn(ACTOR_COIN, 0, m_pos, 0, m_area_id, -1);
        if (coin != 0) {
            coin->m_speed.x = 0;
            coin->m_speed.y = 0;
            coin->m_speed.z = 0;
        }
    }
}

void daFPknBall_c::update_visuals() {
    Vector3 pos;
    Vector3 shadow_pos;

    pos = m_pos;
    if (m_mirrored != 0)
        pos.x *= -1;
    pos.y += s_trail_height_by_variant[m_variant];

    m_trail_effect = Particle::System::new_clean_particle(m_trail_effect, s_trail_particle_by_variant[m_variant],
                                                      pos.x, pos.y, pos.z, 0);

    m_spark_effect = (void *)Particle::System::New((u32)m_spark_effect, s_spark_particle_by_variant[m_variant],
                                                 pos.x, pos.y, pos.z, 0, 0);

    pos = m_pos;
    if (m_mirrored != 0)
        pos.x *= -1;
    vec3_asr(&shadow_pos, &pos, FPKN_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, shadow_pos.x, shadow_pos.y, shadow_pos.z);
    m_shadow_mat = g_scratch_mtx;
    drop_shadow_rad_height(m_shadow_model, m_shadow_mat, FX32_CONST(40), FX32_CONST(100), FPKN_SHADOW_ALPHA);
}

int daFPknBall_c::Render() {
    return 1;
}

int daFPknBall_c::Behavior() {
    Vector3 dust_pos1;
    Vector3 spark_pos;
    Vector3 dust_pos2, dust_pos3, dust_arg1, dust_arg2, dust_arg3;
    int flags;
    int clsn_result;
    void *hit_actor;
    int flat_speed;
    int hit_by_id;

    flags = m_flags;
    {
        int b = (flags & MFLAG_YOSHI_MOUTH_A) != 0;
        if (b) {
            update_visuals();
            return 1;
        }
    }
    {
        int b = (flags & MFLAG_YOSHI_MOUTH_B) != 0;
        if (b)
            return 1;
    }

    clsn_result = this->update_kill_by_wall_or_ground(&m_with_mesh_clsn, 0, FPKN_KILL_MODE);
    if (clsn_result != 0) {
        if (clsn_result == FPKN_KILL_RESULT_HIT) {
            dust_pos1 = m_pos;
            if (m_mirrored != 0)
                dust_pos1.x *= -1;
            dust_pos1.y += FX32_CONST(80);
            dust_arg1 = dust_pos1;
            disappear_poof_dust_at(dust_arg1);
        } else {
            update_visuals();
        }
        return 1;
    }

    m_target_player = closest_player();
    if (m_target_player != 0 && m_variant != VARIANT_KEEPS_HEADING) {
        m_target_angle_y = vec3_horz_angle(&m_pos, &m_target_player->m_pos);
    } else {
        m_target_angle_y = m_angle.y;
    }

    hit_by_id = md_cc_ac_c.other_owner;
    if (hit_by_id != 0) {
        if ((md_cc_ac_c.hit_flags & DCC_YOSHI_TONGUE) == 0) {
            hit_actor = dActor_c::find_with_id(hit_by_id);
            if (hit_actor != 0) {
                if (md_cc_ac_c.hit_flags & HIT_MEGA_CHARACTER) {
                    m_flags &= ~FPKN_BALL_CLEAR_FLAGS;
                    m_prev_angle.y = vec3_horz_angle(&((dActor_c *)hit_actor)->m_pos, &m_pos);
                    m_horz_speed = FX32_CONST(10);
                    m_speed.y = FX32_CONST(40);
                    m_death_timer = FPKN_DEATH_FRAMES;
                    m_spin_rate_x = 0;
                    m_spin_rate_y = 0;
                    m_spin_rate_z = 0;
                    m_death_state = ENEMY_DEATH_INVINCIBLE_CHAR;
                    m_vert_accel = -FX32_CONST(2);
                    m_terminal_velocity = -FX32_CONST(50);
                    Sound::play_bank0(NCS_SE_PT_HIT_S, m_cam_space_pos);
                    spark_pos = m_pos;
                    spark_pos.y += on_aimed_at_with_egg();
                    Particle::System::new_simple(PTCL_KNOCK_AWAY_A, spark_pos.x, spark_pos.y,
                                                spark_pos.z);
                    Particle::System::new_simple(PTCL_KNOCK_AWAY_B, spark_pos.x, spark_pos.y,
                                                spark_pos.z);
                    update_visuals();
                    md_cc_ac_c.clear();
                    return 1;
                }
                {
                    int hitPlayer = ((daPly_c *)hit_actor)->actorID == ACTOR_PLAYER;
                    if (hitPlayer && ((daPly_c *)hit_actor)->m_is_metal == 0 &&
                        ((daPly_c *)hit_actor)->m_is_vanish == 0) {
                        ((daPly_c *)hit_actor)->burn();
                        {
                            dust_pos2 = m_pos;
                            if (m_mirrored != 0)
                                dust_pos2.x *= -1;
                            dust_pos2.y += FX32_CONST(80);
                            dust_arg2 = dust_pos2;
                            disappear_poof_dust_at(dust_arg2);
                        }
                        if (m_variant == VARIANT_COIN_DROP)
                            play_bank3_sound_at_position(NCS_SE_SCT_KTL_FIRE_GO_OUT, &m_cam_space_pos);
                        mark_for_destruction();
                    }
                }
            }
        } else {
            md_cc_ac_c.flags |= DCC_DISABLED;
        }
    }

    d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);
    if (approach_linear(m_horz_speed, m_target_speed, FPKN_ACCEL_STEP) != 0) {
        approach_linear(m_prev_angle.y, m_target_angle_y, FPKN_TURN_STEP);
    }

    flat_speed = (m_horz_speed * FX_CosIdx((u16)m_prev_angle.x >> 4)) / 0x1000;
    m_speed.x = (flat_speed * FX_SinIdx((u16)m_prev_angle.y >> 4)) / 0x1000;
    m_speed.y = (-m_horz_speed * FX_SinIdx((u16)m_prev_angle.x >> 4)) / 0x1000;
    m_speed.z = (flat_speed * FX_CosIdx((u16)m_prev_angle.y >> 4)) / 0x1000;
    m_pos.x += m_speed.x;
    m_pos.y += m_speed.y;
    m_pos.z += m_speed.z;

    md_cc_ac_c.clear();
    md_cc_ac_c.Update();
    m_distance_flown += m_horz_speed;

    if (m_distance_flown > m_max_distance || m_with_mesh_clsn.is_on_wall() != 0 ||
        m_with_mesh_clsn.touches_water() != 0) {
        u8 variant = m_variant;
        if (variant == VARIANT_DROPS_ITEM) {
            try_drop_item();
        } else if (variant == VARIANT_COIN_DROP && m_with_mesh_clsn.is_on_wall() == 0) {
            try_drop_coin();
        }
        {
            dust_pos3 = m_pos;
            if (m_mirrored != 0)
                dust_pos3.x *= -1;
            dust_pos3.y += FX32_CONST(80);
            dust_arg3 = dust_pos3;
            disappear_poof_dust_at(dust_arg3);
        }
        if (m_variant == VARIANT_COIN_DROP)
            play_bank3_sound_at_position(NCS_SE_SCT_KTL_FIRE_GO_OUT, &m_cam_space_pos);
        mark_for_destruction();
    }

    m_state_timer += 1;
    update_visuals();
    return 1;
}

int daFPknBall_c::init_resources() {
    if (m_shadow_model.init_cylinder() == 0)
        return 0;
    md_cc_ac_c.Init(this, FX32_CONST(40), FX32_CONST(80), DCC_CHAR_MOVEMENT | DCC_ENEMY, 0);
    m_with_mesh_clsn.Init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);
    m_with_mesh_clsn.start_detecting_water();
    m_state_timer = 0;
    m_unused_angle = 0;
    m_distance_flown = 0;
    m_max_distance = FX32_CONST(1500);
    m_variant = param1 & FPKN_VARIANT_MASK;
    m_trail_effect = 0;
    m_spark_effect = 0;
    {
        unsigned char v = m_variant;
        if (v != VARIANT_DROPS_ITEM && v != VARIANT_COIN_DROP) {
            md_cc_ac_c.vuln_flags |= DCC_YOSHI_TONGUE;
        }
    }
    return 1;
}

s32 daFPknBall_c::on_yoshi_try_eat() {
    unsigned char b = m_variant;
    if (b != VARIANT_DROPS_ITEM && b != VARIANT_COIN_DROP)
        return YOSHI_EAT_FIRE;
    return YOSHI_EAT_NONE;
}

daFPknBall_c *da_f_pkn_ball_c_class_init() {
    return new daFPknBall_c();
}

extern "C" SpawnInfo<daFPknBall_c> g_profile_fpakun_ball = {
    da_f_pkn_ball_c_class_init,
    0x00fe,
    0x0070,
    0x00000002,
    0x00050000,
    0x00050000,
    0x01000000,
    0x00500000,
};
