#include "game/game_common.h"
#include "engine/math/vector3_s16.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "game/actors/enemy/piranha_plant.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "game/actor/spawn_params.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"

#define PKN_DIST_NONE 0x7fffffff

#define PKN_FLAGS_BASE 0x10000000

#define PKN_HURT_DAMAGE 3

#define PKN_NUM_ANIM_FILES 6
#define PKN_NUM_POSE_BONES 5

#define PKN_STATE_WAKE_STATE_TIMER_FRAMES_LIMIT 11
#define PKN_STATE_DIE_STATE_TIMER_FRAMES_LIMIT 10

#define PKN_POS_SHIFT 3
#define PKN_BUBBLE_DIST 0xe0
#define PKN_KILL_MODE 1
#define PKN_KILLED_BY_INVINCIBLE_CHAR 2
#define PKN_BGM_FADE_RATE 0x1451
#define PKN_BITE_FRAME_1 0x10
#define PKN_BITE_FRAME_2 0x20
#define PKN_BITE_FRAME_3 0x34
#define PKN_BITE_FRAME_4 0x4b
#define PKN_SHRINK_STEP 0xa3
#define PKN_REGROW_START_SCALE 0x4cc
#define PKN_REGROW_STEP 0x52
#define PKN_HEAD_BONE 6
#define PKN_HEAD_LIFT_UNITS 0x14
#define PKN_BUBBLE_PEAK_FRAME 0x28
#define PKN_BUBBLE_GROWTH_DIVISOR 10
#define PKN_BUBBLE_BASE_SCALE 0x400
#define PKN_BUBBLE_RAISE_UNITS 0x18

#define PKN_VULN_FLAGS (DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_EGG | DCC_FIRE)
#define PKN_HIT_MASK (DCC_MEGA_CHARACTER | DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | 0x20800)

#define STATE_WAIT 0
#define STATE_SLEEP 1
#define STATE_BITE 2
#define STATE_WAKE 3
#define STATE_DOZE 4
#define STATE_DIE 5
#define STATE_SHRINK 6
#define STATE_GONE 7
#define STATE_REGROW 8

#define ACTOR_YOSHI_EGG 9
#define ACTOR_PLAYER 191
#define ACTOR_BLUE_COIN 290

enum DaPknCAssetId {
    ASSET_PAKKUN_ATTACK_BCA = 0x03cf,
    ASSET_PAKKUN_DEAD_BCA = 0x03d0,
    ASSET_PAKKUN_FIRE_BCA = 0x03d1,
    ASSET_PAKKUN_FIRE_ED_BCA = 0x03d2,
    ASSET_PAKKUN_MODEL_BMD = 0x03d3,
    ASSET_PAKKUN_SLEEP_BCA = 0x03d4,
    ASSET_PAKKUN_SLEEP_LOOP_BCA = 0x03d5
};

ModelFileRef g_pakkun_model_model_file(ASSET_PAKKUN_MODEL_BMD);
AnimationFileRef g_pakkun_attack_animation_file(ASSET_PAKKUN_ATTACK_BCA);
AnimationFileRef g_pakkun_dead_animation_file(ASSET_PAKKUN_DEAD_BCA);
AnimationFileRef g_pakkun_sleep_animation_file(ASSET_PAKKUN_SLEEP_BCA);
AnimationFileRef g_pakkun_sleep_loop_animation_file(ASSET_PAKKUN_SLEEP_LOOP_BCA);
AnimationFileRef g_pakkun_fire_animation_file(ASSET_PAKKUN_FIRE_BCA);
AnimationFileRef g_pakkun_fire_ed_animation_file(ASSET_PAKKUN_FIRE_ED_BCA);

extern ModelFileRef g_abuku_model_file;

extern SharedFileRef* const s_pkn_anim_files[6];

typedef void (daPkn_c::*pkn_state_pmf)();

pkn_state_pmf s_pkn_states[9] = {
    &daPkn_c::state_wait,   &daPkn_c::state_sleep, &daPkn_c::state_bite,
    &daPkn_c::state_wake,   &daPkn_c::state_doze,  &daPkn_c::state_die,
    &daPkn_c::state_shrink, &daPkn_c::state_gone,  &daPkn_c::state_regrow,
};

extern void play_bank3_sound_at_position(u32 id, const FxVec3* pos);

extern const u8 s_pose_bones[8] = { 0, 3, 4, 5, 6, 0, 0, 0 };
SharedFileRef* const s_pkn_anim_files[6] = {
    &g_pakkun_attack_animation_file,     &g_pakkun_dead_animation_file, &g_pakkun_sleep_animation_file,
    &g_pakkun_sleep_loop_animation_file, &g_pakkun_fire_animation_file, &g_pakkun_fire_ed_animation_file,
};
extern const int s_die_slide_curve[5] = { 0x78, 0x70, 0x40, 0x10, 0 };
extern const int s_die_unused_curve[5] = { -8, -0x20, -0x30, -0x40, -0x40 };
extern const int s_die_rise_curve[10] = { 0x40, 0x80, 0xc0, 0xd0, 0xd0, 0xd0, 0xd0, 0xc8, 0xc0, 0xc0 };

daPkn_c* da_pkn_c_class_init()
{
    return new daPkn_c();
}

SpawnInfo<daPkn_c> g_profile_pakun
        = { da_pkn_c_class_init, 0x00fa, 0x006c, 0x10000002, 0x64000, 0xc8000, 0x1000000, 0x1000000 };

int daPkn_c::init_resources()
{
    int i;
    FxVec3 v;
    for (i = 0; i < PKN_NUM_ANIM_FILES; i++)
        dExtFrameCtrl_c::load_file(*s_pkn_anim_files[i]);
    load_blue_coin_model();
    dExtSimpleModel_c::load_file(g_pakkun_model_model_file);
    dExtSimpleModel_c::load_file(g_abuku_model_file);
    if (m_anm_model.set_file((BMDFile*)g_pakkun_model_model_file.file_ptr, 1, -1) == 0)
        return 0;
    if (m_model.set_file((BMDFile*)g_abuku_model_file.file_ptr, 1, -1) == 0)
        return 0;
    md_cc_ac_c1.init(this, FX32_CONST(50), FX32_CONST(100), DCC_CHAR_PROJECTILE | DCC_ENEMY, PKN_VULN_FLAGS);
    md_cc_ac_c2.init(this, FX32_CONST(130), FX32_CONST(100), DCC_CHAR_MOVEMENT, PKN_VULN_FLAGS);
    v.x = 0;
    v.y = 0;
    v.z = 0;
    md_cc_ac_pos_c.init(this, v, FX32_CONST(70), FX32_CONST(100), DCC_CHAR_MOVEMENT | DCC_ENEMY, 0);
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;
    m_state = STATE_WAIT;
    m_target_angle_y = m_prev_angle.y;
    m_player_dist = PKN_DIST_NONE;
    m_closest_player = 0;
    m_clsn_enabled = 0;
    m_sub_sound_faded_out = 1;
    m_state_timer = 0;
    m_coin_type = ENEMY_COIN_BLUE;
    m_player_airborne = 0;
    m_with_mesh_clsn.init(this, FX32_CONST(100), FX32_CONST(100), 0, 0);
    m_head_clsn_offset.x = m_pos.x;
    m_head_clsn_offset.y = m_pos.y;
    m_head_clsn_offset.z = m_pos.z;
    {
        FxVec3* home = &m_head_clsn_offset;
        m_home_pos = *home;

        int ang = (u16)m_angle.y >> 4;
        int y0 = m_pos.y;
        int z0 = m_pos.z;
        int cosv = FX_CosIdx(ang);
        int sinv = FX_SinIdx(ang);
        int z = cosv * PKN_BUBBLE_DIST + z0;
        int y = y0 + FX32_CONST(55.5);
        int x = sinv * PKN_BUBBLE_DIST + m_pos.x;
        m_bubble_pos.x = x;
        m_bubble_pos.y = y;
        m_bubble_pos.z = z;
    }
    m_particle_handle2 = 0;
    m_particle_handle = m_particle_handle2;
    m_loop_sound_handle = 0;
    m_anm_model.set_anim((BCAFile*)g_pakkun_sleep_loop_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daPkn_c::behavior()
{
    int r;
    int old;
    int cur;
    r = update_kill_by_invincible_char(m_with_mesh_clsn, m_anm_model, PKN_KILL_MODE);
    if (r != 0) {
        if (r == PKN_KILLED_BY_INVINCIBLE_CHAR) {
            m_coin_type = ENEMY_COIN_NONE;
            m_state = STATE_GONE;
            m_scale.x = 0;
            m_scale.y = 0;
            m_scale.z = 0;
            m_pos.x = m_home_pos.x;
            m_pos.y = m_home_pos.y;
            m_pos.z = m_home_pos.z;
        }
        return 1;
    }
    make_vanish_luigi_work(md_cc_ac_c1);
    m_anm_model.advance();
    track_closest_player();
    old = m_state;
    (this->*s_pkn_states[old])();
    m_state_timer++;
    cur = m_state;
    if (old != cur) {
        if (cur == STATE_DIE) {
            m_flags &= ~PKN_FLAGS_BASE;
        }
        m_state_timer = 0;
        m_loop_sound_handle = 0;
    }
    update_pose();
    md_cc_ac_c1.clear();
    md_cc_ac_c2.clear();
    md_cc_ac_pos_c.clear();
    if (m_clsn_enabled != 0) {
        md_cc_ac_c1.refresh_frame();
        md_cc_ac_c2.refresh_frame();
        if (m_state == STATE_BITE) {
            md_cc_ac_pos_c.set_pos_relative_to_actor(m_head_clsn_offset);
            md_cc_ac_pos_c.refresh_frame();
        }
    }
    return 1;
}

int daPkn_c::render()
{
    if (m_scale.x == 0)
        return 1;
    m_anm_model.render(&m_scale);
    if (m_anm_model.file == g_pakkun_sleep_loop_animation_file.file_ptr)
        m_model.render(&m_bubble_scale);
    return 1;
}

void daPkn_c::on_pending_destroy()
{ }

int daPkn_c::cleanup_resources()
{
    int i;
    g_pakkun_model_model_file.release();
    for (i = 0; i < PKN_NUM_ANIM_FILES; i++)
        s_pkn_anim_files[i]->release();
    unload_blue_coin_model();
    g_abuku_model_file.release();
    return 1;
}

void daPkn_c::state_wait()
{
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;
    m_clsn_enabled = 1;
    m_flags |= PKN_FLAGS_BASE;
    m_anm_model.set_anim((BCAFile*)g_pakkun_sleep_loop_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    if (m_player_dist < FX32_CONST(1200))
        m_state = STATE_SLEEP;
    check_hits();
}

void daPkn_c::state_sleep()
{
    m_clsn_enabled = 1;
    if (m_anm_model.finished() || m_anm_model.will_hit_frame(0))
        m_anm_model.set_anim((BCAFile*)g_pakkun_sleep_loop_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    int thr = (m_player_airborne != 0) ? FX32_CONST(300) : FX32_CONST(400);
    if (m_player_dist < thr && player_moving_fast()) {
        m_anm_model.set_anim((BCAFile*)g_pakkun_sleep_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        m_state = STATE_WAKE;
        play_bank3_sound_at_position(NCS_SE_SCT_PKF_AWAKE, &m_cam_space_pos);
        ParticleFx::EffectSystem::new_simple(PTCL_PIRANHA_WAKE_A, m_bubble_pos.x, m_bubble_pos.y, m_bubble_pos.z);
        ParticleFx::EffectSystem::new_simple(PTCL_PIRANHA_WAKE_B, m_bubble_pos.x, m_bubble_pos.y, m_bubble_pos.z);
        return;
    }
    m_loop_sound_handle = Audio::play_long(
            m_loop_sound_handle, NCS_SEQARC_SCENE, NCS_SE_SCT_PKF_SLEEP_LV, m_cam_space_pos, 0
    );
    if (m_player_dist < FX32_CONST(850)) {
        Audio::play_sub(NCS_BGM_PUKKUN, 0, SOUND_VOLUME_MAX, PKN_BGM_FADE_RATE, 0);
        m_sub_sound_faded_out = 0;
    } else if (m_sub_sound_faded_out == 0) {
        if (Audio::play_sub(NCS_BGM_PUKKUN, SOUND_VOLUME_MAX, 0, PKN_BGM_FADE_RATE, 0))
            m_sub_sound_faded_out = 1;
    }
    check_hits();
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

static inline int is_actor_id(dActor_c* actor, int id)
{
    return actor->actor_id_value == id;
}

void daPkn_c::state_bite()
{
    dActor_c* actor;
    u32 flags;
    FxVec3 pos1;
    FxVec3 pos2;

    m_clsn_enabled = 1;

    if (m_anm_model.will_hit_frame(PKN_BITE_FRAME_1) || m_anm_model.will_hit_frame(PKN_BITE_FRAME_2)
        || m_anm_model.will_hit_frame(PKN_BITE_FRAME_3) || m_anm_model.will_hit_frame(PKN_BITE_FRAME_4)) {
        play_bank3_sound_at(NCS_SE_SCT_PKF_ATTACK, &m_cam_space_pos);
    }

    approach_linear(m_prev_angle.y, m_target_angle_y, DEG(11.25));
    m_angle.y = m_prev_angle.y;

    if (m_anm_model.finished() != 0) {
        int thr;
        if (m_player_airborne != 0)
            thr = FX32_CONST(300);
        else
            thr = FX32_CONST(400);
        thr = thr + FX32_CONST(100);
        if (m_player_dist > thr)
            m_state = STATE_DOZE;
        else
            m_anm_model.curr_frame = 0;
    }

    if (md_cc_ac_c1.other_owner != 0) {
        actor = dActor_c::find_with_id(md_cc_ac_c1.other_owner);
        if (actor != 0) {
            if (is_player_actor(actor)) {
                flags = md_cc_ac_c1.hit_flags;
                if (flags & DCC_MEGA_CHARACTER) {
                    ((daPly_c*)actor)->inc_mega_kill_count();
                    play_bank3_sound_at_position(NCS_SE_SCT_HIT_SMALL, &m_cam_space_pos);
                    die();
                    return;
                }
                if (((daPly_c*)actor)->m_is_metal != 0) {
                    die();
                    return;
                }
                if (((daPly_c*)actor)->m_is_vanish == 0) {
                    pos1.x = m_pos.x;
                    pos1.y = m_pos.y;
                    pos1.z = m_pos.z;
                    ((daPly_c*)actor)->hurt(pos1, PKN_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
                    return;
                }
                if ((flags & DCC_FIRE) == 0)
                    return;
                die();
                return;
            }
            if ((md_cc_ac_c1.hit_flags & DCC_EGG) != 0) {
                if (is_actor_id(actor, ACTOR_YOSHI_EGG)) {
                    die();
                    return;
                }
            }
        }
    }

    if (md_cc_ac_c2.other_owner != 0) {
        actor = dActor_c::find_with_id(md_cc_ac_c2.other_owner);
        if (actor != 0) {
            if (is_player_actor(actor)) {
                if ((md_cc_ac_c1.hit_flags & DCC_MEGA_CHARACTER) != 0) {
                    ((daPly_c*)actor)->inc_mega_kill_count();
                    play_bank3_sound_at_position(NCS_SE_SCT_HIT_SMALL, &m_cam_space_pos);
                    die();
                    return;
                }
                if (((daPly_c*)actor)->m_is_metal != 0) {
                    die();
                    return;
                }
                if ((md_cc_ac_c2.hit_flags & DCC_FIRE) == 0)
                    return;
                die();
                return;
            }
            if ((md_cc_ac_c2.hit_flags & DCC_EGG) != 0) {
                if (is_actor_id(actor, ACTOR_YOSHI_EGG)) {
                    die();
                    return;
                }
            }
        }
    }

    if (md_cc_ac_pos_c.other_owner == 0)
        return;
    actor = dActor_c::find_with_id(md_cc_ac_pos_c.other_owner);
    if (actor == 0)
        return;
    if (!is_player_actor(actor))
        return;
    if ((md_cc_ac_pos_c.hit_flags & DCC_MEGA_CHARACTER) != 0) {
        ((daPly_c*)actor)->inc_mega_kill_count();
        play_bank3_sound_at_position(NCS_SE_SCT_HIT_SMALL, &m_cam_space_pos);
        die();
        return;
    }
    if (((daPly_c*)actor)->m_is_metal != 0)
        return;
    pos2.x = m_pos.x;
    pos2.y = m_pos.y;
    pos2.z = m_pos.z;
    ((daPly_c*)actor)->hurt(pos2, PKN_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
}

void daPkn_c::state_wake()
{
    Audio::play_sub(NCS_BGM_PUKKUN, SOUND_VOLUME_MAX, 0, FX32_CONST(12.7), 0);
    if (check_hits() != 0)
        return;
    if (m_state_timer <= PKN_STATE_WAKE_STATE_TIMER_FRAMES_LIMIT)
        return;
    if (!m_anm_model.finished())
        return;
    m_anm_model.set_anim((BCAFile*)g_pakkun_attack_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    m_state = STATE_BITE;
}

void daPkn_c::state_doze()
{
    m_clsn_enabled = 1;
    if (m_anm_model.finished()) {
        m_anm_model.set_anim((BCAFile*)g_pakkun_sleep_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        m_state = STATE_SLEEP;
    } else {
        int thresh = (m_player_airborne != 0) ? FX32_CONST(300) : FX32_CONST(400);
        if (m_player_dist < thresh) {
            if (player_moving_fast() != 0) {
                m_anm_model.curr_frame = 0;
                m_state = STATE_BITE;
            }
        }
    }
}

void daPkn_c::state_die()
{
    FxVec3 pos;

    Audio::play_sub(NCS_BGM_PUKKUN, SOUND_VOLUME_MAX, 0, FX32_CONST(12.7), 0);
    m_clsn_enabled = 0;
    if (m_state_timer < PKN_STATE_DIE_STATE_TIMER_FRAMES_LIMIT) {
        pos.x = m_pos.x;
        pos.y = m_pos.y;
        pos.z = m_pos.z;
        pos.x += s_die_slide_curve[m_state_timer] * FX_SinIdx((u16)m_angle.y >> 4);
        pos.z += s_die_slide_curve[m_state_timer] * FX_CosIdx((u16)m_angle.y >> 4);
        pos.y += s_die_rise_curve[m_state_timer] << 12;
        m_particle_handle = ParticleFx::EffectSystem::New(
                m_particle_handle, PTCL_PIRANHA_DEATH_BURST, pos.x, pos.y, pos.z, 0, 0
        );
    }
    if (m_anm_model.finished() == 0)
        return;
    m_state = STATE_SHRINK;
    m_particle_handle2 = 0;
    m_particle_handle = m_particle_handle2;
}

void daPkn_c::state_shrink()
{
    int scale;

    m_clsn_enabled = 0;
    scale = m_scale.x;
    if (m_state_timer == 0) {
        play_bank3_sound_at_position(NCS_SE_SCT_HNA_SMALL, &m_cam_space_pos);
        scale = FX32_CONST(1.0);
    }

    m_particle_handle = ParticleFx::EffectSystem::New(
            m_particle_handle, PTCL_PIRANHA_DEATH_SMOKE_A, m_pos.x, m_pos.y + FX32_CONST(30), m_pos.z, 0, 0
    );
    m_particle_handle2 = ParticleFx::EffectSystem::New(
            m_particle_handle2, PTCL_PIRANHA_DEATH_SMOKE_B, m_pos.x, m_pos.y + FX32_CONST(30), m_pos.z, 0, 0
    );

    if (scale > 0) {
        scale = scale - PKN_SHRINK_STEP;
    } else {
        scale = 0;
        if (m_coin_type != ENEMY_COIN_NONE) {
            FxVec3 v(m_pos.x, m_pos.y + FX32_CONST(120), m_pos.z);
            dActor_c::spawn(ACTOR_BLUE_COIN, 0, v, 0, m_area_id, -1);
            m_coin_type = ENEMY_COIN_NONE;
        }
        m_state = STATE_GONE;
    }
    m_scale.x = scale;
    m_scale.y = scale;
    m_scale.z = scale;
}

void daPkn_c::state_gone()
{
    m_clsn_enabled = 0;
    if (m_player_dist <= FX32_CONST(1200))
        return;
    m_state = STATE_REGROW;
    m_particle_handle2 = 0;
    m_particle_handle = m_particle_handle2;
    m_anm_model.set_anim((BCAFile*)g_pakkun_sleep_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
}

void daPkn_c::state_regrow()
{
    int v;
    m_clsn_enabled = 0;
    v = m_scale.x;
    if (m_state_timer == 0)
        v = PKN_REGROW_START_SCALE;
    if (v < FX32_CONST(1)) {
        v += PKN_REGROW_STEP;
    } else {
        m_state = STATE_WAIT;
        v = FX32_CONST(1);
    }
    m_scale.x = v;
    m_scale.y = v;
    m_scale.z = v;
}

void daPkn_c::track_closest_player()
{
    FxVec3 v;
    m_closest_player = closest_player();
    daPly_c* p = m_closest_player;
    if (p != 0) {
        FxVec3* pos = &p->m_pos;
        v.x = pos->x;
        v.y = pos->y;
        v.z = pos->z;
        m_player_dist = vec3_dist(&m_pos, &v);
        m_target_angle_y = vec3_horz_angle(&m_pos, &v);
        m_player_airborne = m_closest_player->m_is_airborne;
    } else {
        m_player_dist = PKN_DIST_NONE;
        m_target_angle_y = m_angle.y;
    }
}

int daPkn_c::player_moving_fast()
{
    daPly_c* p = m_closest_player;
    if (p == 0)
        return 0;
    if (p->m_speed.y > FX32_CONST(10))
        return 1;
    return p->m_horz_speed > FX32_CONST(10);
}

int daPkn_c::check_hits()
{
    daPly_c* actor;
    u32 flags;
    u32 id;

    id = md_cc_ac_c1.other_owner;
    if (id != 0) {
        actor = static_cast<daPly_c*>(dActor_c::find_with_id(id));
        if (actor != 0) {
            if (is_player_actor(actor)) {
                flags = md_cc_ac_c1.hit_flags & PKN_HIT_MASK;
                if (flags != 0) {
                    if (flags & DCC_MEGA_CHARACTER) {
                        actor->inc_mega_kill_count();
                        play_bank3_sound_at_position(NCS_SE_SCT_HIT_SMALL, &m_cam_space_pos);
                    }
                    play_landing_sound(flags);
                    die();
                } else if (jumped_on_by_player(md_cc_ac_c1, *actor) != 0) {
                    actor->bounce_off(FX32_CONST(40));
                    die();
                } else if (md_cc_ac_c1.hit_flags & DCC_FIRE) {
                    die();
                } else {
                    FxVec3 v;
                    v.x = m_pos.x;
                    v.y = m_pos.y;
                    v.z = m_pos.z;
                    actor->hurt(v, PKN_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
                    m_anm_model.set_anim(
                            (BCAFile*)g_pakkun_sleep_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
                    );
                    m_anm_model.set_flags(ANIM_PLAY_ONCE);
                    m_state = STATE_WAKE;
                    play_bank3_sound_at_position(NCS_SE_SCT_PKF_AWAKE, &m_cam_space_pos);
                    return 0;
                }
                return 1;
            } else if (md_cc_ac_c1.hit_flags & DCC_EGG) {
                if (is_actor_id(actor, ACTOR_YOSHI_EGG)) {
                    die();
                    return 1;
                }
            }
        }
    }

    id = md_cc_ac_c2.other_owner;
    if (id != 0) {
        actor = static_cast<daPly_c*>(dActor_c::find_with_id(id));
        if (actor != 0) {
            if (is_player_actor(actor)) {
                flags = md_cc_ac_c2.hit_flags & PKN_HIT_MASK;
                if (flags != 0) {
                    if (flags & DCC_MEGA_CHARACTER) {
                        actor->inc_mega_kill_count();
                        play_bank3_sound_at_position(NCS_SE_SCT_HIT_SMALL, &m_cam_space_pos);
                    }
                    play_landing_sound(flags);
                    die();
                    return 1;
                }
                if (jumped_on_by_player(md_cc_ac_c1, *actor) != 0) {
                    actor->bounce_off(FX32_CONST(40));
                    die();
                    return 1;
                }
                if (md_cc_ac_c2.hit_flags & DCC_FIRE) {
                    die();
                    return 1;
                }
            } else if (md_cc_ac_c2.hit_flags & DCC_EGG) {
                if (is_actor_id(actor, ACTOR_YOSHI_EGG)) {
                    die();
                    return 1;
                }
            }
        }
    }
    return 0;
}

void daPkn_c::update_pose()
{
    ShortVec3 ang;
    Mat4x3 saved;
    FxVec3 bubble_pos;
    FxVec3 pos;
    int i;
    int scale;

    vec3_asr(&pos, &m_pos, PKN_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, pos.x, pos.y, pos.z);
    saved = g_scratch_mtx;
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_angle.y);
    m_anm_model.mat4x3 = g_scratch_mtx;

    ang.x = 0;
    ang.y = 0;
    ang.z = 0;
    {
        ModelJoint* bones = m_anm_model.data.bones;
        for (i = 0; i < PKN_NUM_POSE_BONES; i++)
            ang.y += (s16)bones[s_pose_bones[i]].rot_y;
    }

    m_head_clsn_offset.x = 0;
    m_head_clsn_offset.y = 0;
    m_head_clsn_offset.z = 0;
    g_scratch_mtx = saved;
    MTX_Concat43(&m_anm_model.data.transforms[PKN_HEAD_BONE], &g_scratch_mtx, &g_scratch_mtx);
    m_head_clsn_offset.x = g_scratch_mtx.t.x;
    m_head_clsn_offset.y = g_scratch_mtx.t.y;
    m_head_clsn_offset.z = g_scratch_mtx.t.z;
    vec3_lsl_in_place(&m_head_clsn_offset, PKN_POS_SHIFT);
    VEC_Subtract(&m_head_clsn_offset, &m_pos, &m_head_clsn_offset);

    m_head_clsn_offset.y -= FX_SinCosTable_[((u16)ang.x >> 4) << 1] * PKN_HEAD_LIFT_UNITS + FX32_CONST(50);
    m_head_clsn_offset.z += FX32_CONST(50);

    bubble_pos = m_pos;

    {
        int rr = ((u32)(m_anm_model.curr_frame << 4) >> 0x10);
        int d = rr - PKN_BUBBLE_PEAK_FRAME;
        if (d < 0)
            d = -d;
        scale = ((d << 12) / PKN_BUBBLE_GROWTH_DIVISOR) + PKN_BUBBLE_BASE_SCALE;
        if (scale < FX32_CONST(0.5))
            scale = FX32_CONST(0.5);
        m_bubble_scale.x = scale;
        m_bubble_scale.y = scale;
        m_bubble_scale.z = scale;
    }

    bubble_pos.x += FX_SinIdx((u16)m_angle.y >> 4) * PKN_BUBBLE_DIST;
    scale = scale - FX32_CONST(0.75);
    bubble_pos.z += FX_CosIdx((u16)m_angle.y >> 4) * PKN_BUBBLE_DIST;
    bubble_pos.y += scale * PKN_BUBBLE_RAISE_UNITS + FX32_CONST(56);

    m_bubble_pos = bubble_pos;

    matrix4_x3_from_translation(&m_model.mat4x3, bubble_pos.x >> 3, bubble_pos.y >> 3, bubble_pos.z >> 3);
}

s32 daPkn_c::on_aimed_at_with_egg()
{
    return FX32_CONST(70);
}

void daPkn_c::enter_lunge(int frame)
{
    m_state = STATE_BITE;
    m_anm_model.set_anim((BCAFile*)g_pakkun_attack_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    m_anm_model.curr_frame = (u16)frame << 12;
}

void daPkn_c::die()
{
    play_bank3_sound_at(NCS_SE_SCT_PKF_DOWN, &m_cam_space_pos);
    m_state = STATE_DIE;
    m_anm_model.set_anim((BCAFile*)g_pakkun_dead_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
}

u32 s_pkn_bss_tail[6];
