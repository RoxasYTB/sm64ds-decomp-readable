enum ScuttlebugAssetId {
    ASSET_SPIDER_BMD = 0x0425,
    ASSET_SPIDER_WALK_BCA = 0x0426
};

#include "game/game_common.h"
#include "engine/particle/particle_effect_ids.h"
#include "game/actors/enemy/scuttlebug.h"
#include "engine/collision/terrain_query_ground.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/animation/frame_control.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_player.h"
#include "engine/particle/particle_engine.h"
#include "engine/math/approach.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define SPD_INIT_RESOURCES_TIMER_FRAMES 60
#define SPD_ST_WAIT_INIT_TIMER_FRAMES 30
#define SPD_ST_LEAP_MAIN_TIMER_FRAMES 60
#define SPD_ST_RECOIL_MAIN_TIMER_FRAMES 60
#define SPD_ST_KNOCKED_AWAY_INIT_TIMER_FRAMES 45

#define SPD_VULN_FLAGS (DCC_MEGA_CHARACTER | DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | DCC_YOSHI_TONGUE | DCC_FIRE | 0x20800)
#define SPD_HIT_MASK (DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | DCC_FIRE | 0x20800)

#define SPD_SHADOW_ALPHA 15

#define STATE_WAIT 0
#define STATE_DROP 1
#define STATE_WALK 2
#define STATE_LEAP 3
#define STATE_RECOIL 4
#define STATE_RETURN 5
#define STATE_EATEN 6
#define STATE_SPIT 7
#define STATE_KNOCKED_AWAY 8

#define MFLAG_CLIP_BEHAVIOR 0x1
#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000
#define SPD_PROFILE_FLAG_10000000 0x10000000
#define SPD_PROFILE_FLAG_80000 0x80000
#define SPD_PERCENT 100
#define SPD_COIN_COUNT 3
#define SPD_DROP_BOUNCE_PERCENT 40
#define SPD_SPIT_BOUNCE_PERCENT 60
#define SPD_WALK_TURN_RATE 0x2bc
#define SPD_FOOT_FRAME_B 8
#define SPD_FOOT_FRAME_C 0x17
#define SPD_FOOT_FRAME_D 0x1f
#define SPD_STEP_WINDOW 2
#define SPD_LEAP_FOOT_B 8
#define SPD_LEAP_FOOT_C 0x18
#define SPD_LEAP_FOOT_D 0x20

#define ACTOR_PLAYER 191

typedef int (daSpd_c::*PMF)();

typedef struct {
    PMF enter, m_run;
} scuttlebug_state_row;

extern "C" int angle_delta(int a, int b);

void play_bank3_sound_at_position(unsigned int id, const FxVec3* pos);

ModelFileRef g_spider_model_file(ASSET_SPIDER_BMD);
AnimationFileRef g_spider_walk_animation_file(ASSET_SPIDER_WALK_BCA);

PMF s_spd_states[18] = {
    &daSpd_c::st_wait_init,   &daSpd_c::st_wait_main,         &daSpd_c::st_drop_init,
    &daSpd_c::st_drop_main,   &daSpd_c::st_walk_init,         &daSpd_c::st_walk_main,
    &daSpd_c::st_leap_init,   &daSpd_c::st_leap_main,         &daSpd_c::st_recoil_init,
    &daSpd_c::st_recoil_main, &daSpd_c::st_return_init,       &daSpd_c::st_return_main,
    &daSpd_c::st_eaten_init,  &daSpd_c::st_eaten_main,        &daSpd_c::st_spit_init,
    &daSpd_c::st_spit_main,   &daSpd_c::st_knocked_away_init, &daSpd_c::st_knocked_away_main,
};

daSpd_c* da_spd_c_class_init(void)
{
    return new daSpd_c();
}

void daSpd_c::on_turn_into_egg(daPly_c& player)
{
    if (player.is_collecting_cap())
        give_player_coins(player, m_coin_count, 0);
    else
        player.register_egg_coin_count(m_coin_count, 0, 0);
    if (create_param != 0) {
        m_coin_count = 0;
        m_flags &= ~MFLAG_YOSHI_MOUTH_B;
        set_state(STATE_WAIT);
    } else {
        mark_for_destruction();
    }
}

int daSpd_c::init_resources()
{
    BMDFile* mf = dExtSimpleModel_c::load_file(g_spider_model_file);
    m_anm_model.set_file(mf, 1, -1);
    dExtFrameCtrl_c::load_file(g_spider_walk_animation_file);
    if (m_shadow_model.init_cylinder() == 0)
        return 0;
    md_cc_ac_c.init(this, FX32_CONST(70), FX32_CONST(100), DCC_ENEMY, SPD_VULN_FLAGS);
    m_with_mesh_clsn.init(this, FX32_CONST(80), FX32_CONST(80), (Vector316*)0, (Vector316*)0);
    m_with_mesh_clsn.start_detecting_water();
    m_home.x = m_pos.x;
    m_home.y = m_pos.y;
    m_home.z = m_pos.z;
    m_home_angle_y = m_angle.y;
    m_anchor.x = m_pos.x;
    m_anchor.y = m_pos.y;
    m_anchor.z = m_pos.z;
    if (create_param != 0)
        set_state(STATE_WAIT);
    else
        set_state(STATE_WALK);
    m_coin_count = SPD_COIN_COUNT;
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;
    m_eating_player = 0;
    m_timer = SPD_INIT_RESOURCES_TIMER_FRAMES;
    m_shadow_mtx = g_identity_matrix4x3;
    update_model_and_shadow();
    return 1;
}

int daSpd_c::behavior()
{
    dec_if_above0_short(&m_timer);
    run_state();
    make_vanish_luigi_work(md_cc_ac_c);
    if (m_with_mesh_clsn.hit_anything() && m_with_mesh_clsn.touches_water()) {
        kill_with_coins();
    }
    update_model_and_shadow();
    return 1;
}

static inline int is_in_yoshi_mouth(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
}

int daSpd_c::render()
{
    if (is_in_yoshi_mouth(this) || !m_state)
        return 1;
    m_anm_model.render(0);
    return 1;
}

void daSpd_c::on_pending_destroy()
{ }

int daSpd_c::cleanup_resources()
{
    g_spider_model_file.release();
    g_spider_walk_animation_file.release();
    return 1;
}

void daSpd_c::set_state(int idx)
{
    m_state_row = (scuttlebug_state_row*)s_spd_states + idx;
    call_state_enter();
}

void daSpd_c::call_state_enter()
{
    PMF* p = (PMF*)m_state_row;
    (this->**p)();
}

void daSpd_c::run_state()
{
    PMF* p = (PMF*)m_state_row + 1;
    (this->**p)();
}

int daSpd_c::st_wait_init()
{
    int z;
    short ang;

    m_flags = m_flags & ~(SPD_PROFILE_FLAG_10000000 | MFLAG_CLIP_BEHAVIOR);
    m_pos.x = m_home.x;
    z = 0;
    m_pos.y = m_home.y;
    m_pos.z = m_home.z;
    m_prev_angle.y = m_home_angle_y;
    ang = m_home_angle_y;
    m_angle.x = z;
    m_angle.y = ang;
    m_angle.z = z;
    m_horz_speed = z;
    m_timer = SPD_ST_WAIT_INIT_TIMER_FRAMES;
    md_cc_ac_c.clear();
    m_state = STATE_WAIT;
    return 1;
}

int daSpd_c::st_wait_main()
{
    if (m_timer)
        return 1;
    if (dist_to_c_player() < FX32_CONST(1500))
        set_state(STATE_DROP);
    return 1;
}

int daSpd_c::st_drop_init()
{
    m_vert_accel = -FX32_CONST(4);
    m_terminal_velocity = -FX32_CONST(62);
    m_horz_speed = FX32_CONST(22);
    m_speed.y = FX32_CONST(77);
    m_anm_model.set_anim((BCAFile*)g_spider_walk_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.speed = FX32_ONE;
    m_with_mesh_clsn.set_lim_mov_flag();
    play_bank3_sound_at(NCS_SE_SCT_KMO_JUMP, &m_cam_space_pos);
    m_state = STATE_DROP;
    return 1;
}

int daSpd_c::st_drop_main()
{
    m_anm_model.advance();
    update_pos(&md_cc_ac_c);
    d_bg_ch_actr_update_discrete_no_lava_veneer(&m_with_mesh_clsn);
    if (m_with_mesh_clsn.just_hit_ground()) {
        FxVec3 v = m_pos;
        v.y += FX32_CONST(40);
        ParticleFx::EffectSystem::new_simple(PTCL_LANDING_DUST, v.x, v.y, v.z);
        m_speed.y = m_speed.y * -SPD_DROP_BOUNCE_PERCENT / SPD_PERCENT;
    } else if (m_with_mesh_clsn.is_on_ground()) {
        m_speed.y = 0;
        m_with_mesh_clsn.clear_lim_mov_flag();
        m_anchor.x = m_pos.x;
        m_anchor.y = m_pos.y;
        m_anchor.z = m_pos.z;
        m_flags |= SPD_PROFILE_FLAG_10000000 | MFLAG_CLIP_BEHAVIOR;
        set_state(STATE_WALK);
    }
    check_interactions();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

int daSpd_c::st_walk_init()
{
    if (vec3_dist(&m_pos, &m_anchor) > FX32_CONST(1500)) {
        set_state(STATE_RETURN);
        return 1;
    }
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    m_horz_speed = FX32_CONST(4);
    m_anm_model.set_anim((BCAFile*)g_spider_walk_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.speed = FX32_ONE;
    m_state = STATE_WALK;
    return 1;
}

int daSpd_c::st_walk_main()
{
    m_angle.y = (short)(m_angle.y + SPD_WALK_TURN_RATE);
    m_prev_angle.y = m_angle.y;
    m_anm_model.advance();
    unsigned short f = (unsigned short)(m_anm_model.curr_frame >> 12);
    if (f == 0 || f == SPD_FOOT_FRAME_B || f == SPD_FOOT_FRAME_C || f == SPD_FOOT_FRAME_D) {
        play_bank3_sound_at(NCS_SE_SCT_KMO_WALK, &m_cam_space_pos);
    }
    try_leap_at_player();
    update_pos(&md_cc_ac_c);
    update_clsn_stop_at_ledge(&m_with_mesh_clsn);
    check_interactions();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

int daSpd_c::st_leap_init()
{
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    m_horz_speed = FX32_CONST(15);
    m_speed.y = FX32_CONST(18);
    m_angle.y = m_leap_angle;
    m_prev_angle.y = m_angle.y;
    m_leap_dist += FX32_CONST(300);
    m_anm_model.set_anim((BCAFile*)g_spider_walk_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.speed = FX32_CONST(2.75);
    m_anm_model.curr_frame = 0;
    play_bank3_sound_at(NCS_SE_SCT_KMO_JUMP, &m_cam_space_pos);
    m_state = STATE_LEAP;
    return 1;
}

int daSpd_c::st_leap_main()
{
    m_anm_model.advance();
    m_leap_dist -= FX32_CONST(15);
    if (m_leap_dist <= 0) {
        m_timer = SPD_ST_LEAP_MAIN_TIMER_FRAMES;
        set_state(STATE_WALK);
    }
    update_pos(&md_cc_ac_c);
    update_clsn_stop_at_ledge(&m_with_mesh_clsn);
    check_interactions();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    if (m_with_mesh_clsn.is_on_ground() != 0) {
        unsigned int t = (unsigned int)(m_anm_model.curr_frame << 4) >> 0x10;
        if ((t <= SPD_STEP_WINDOW) || (t >= SPD_LEAP_FOOT_B && t <= SPD_LEAP_FOOT_B + SPD_STEP_WINDOW)
            || (t >= SPD_LEAP_FOOT_C && t <= SPD_LEAP_FOOT_C + SPD_STEP_WINDOW)
            || (t >= SPD_LEAP_FOOT_D && t <= SPD_LEAP_FOOT_D + SPD_STEP_WINDOW)) {
            play_bank3_sound_at(NCS_SE_SCT_KMO_WALK, &m_cam_space_pos);
        }
    }
    return 1;
}

int daSpd_c::st_recoil_init()
{
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    m_horz_speed = -FX32_CONST(4);
    m_speed.y = FX32_CONST(18);
    m_anm_model.set_anim((BCAFile*)g_spider_walk_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.speed = FX32_CONST(2.75);
    play_bank3_sound_at(NCS_SE_SCT_KMO_JUMP, &m_cam_space_pos);
    m_state = STATE_RECOIL;
    return 1;
}

int daSpd_c::st_recoil_main()
{
    m_anm_model.advance();
    if (m_with_mesh_clsn.is_on_ground()) {
        m_timer = SPD_ST_RECOIL_MAIN_TIMER_FRAMES;
        set_state(STATE_WALK);
    }
    update_pos(&md_cc_ac_c);
    update_clsn_stop_at_ledge(&m_with_mesh_clsn);
    check_interactions();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

int daSpd_c::st_return_init()
{
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    m_horz_speed = FX32_CONST(4);
    m_anm_model.set_anim((BCAFile*)g_spider_walk_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.speed = FX32_ONE;
    m_state = STATE_RETURN;
    return 1;
}

int daSpd_c::st_return_main()
{
    short ang = vec3_horz_angle(&m_pos, &m_anchor);
    approach_linear(m_angle.y, ang, SPD_WALK_TURN_RATE);
    m_prev_angle.y = m_angle.y;
    m_anm_model.advance();
    if (vec3_dist(&m_pos, &m_anchor) < FX32_CONST(300))
        set_state(STATE_WALK);
    try_leap_at_player();
    update_pos(&md_cc_ac_c);
    update_clsn_stop_at_ledge(&m_with_mesh_clsn);
    check_interactions();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    unsigned short v = (unsigned short)(m_anm_model.curr_frame >> 0xc);
    if (v == 0 || v == SPD_FOOT_FRAME_B || v == SPD_FOOT_FRAME_C || v == SPD_FOOT_FRAME_D)
        play_bank3_sound_at(NCS_SE_SCT_KMO_WALK, &m_cam_space_pos);
    return 1;
}

int daSpd_c::st_eaten_init()
{
    m_horz_speed = 0;
    m_state = STATE_EATEN;
    return 1;
}

static inline int is_flag_set(dActor_c* actor, u32 bit)
{
    return (actor->m_flags & bit) != 0;
}

static inline int is_being_eaten(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_A) != 0;
}

int daSpd_c::st_eaten_main()
{
    if (is_in_yoshi_mouth(this)) {
        int* src = &m_eating_player->m_pos.x;
        m_pos.x = src[0];
        m_pos.y = src[1];
        m_pos.z = src[2];
    }
    if (is_flag_set(this, ACTOR_FLAG_SPAT_OUT)) {
        set_state(STATE_SPIT);
    } else if (!is_being_eaten(this) && !is_in_yoshi_mouth(this)) {
        m_eating_player = 0;
        set_state(STATE_WALK);
    }
    md_cc_ac_c.clear();
    return 1;
}

int daSpd_c::st_spit_init()
{
    m_flags &= ~(SPD_PROFILE_FLAG_80000 | MFLAG_CLIP_BEHAVIOR);
    m_horz_speed = m_eating_player->m_horz_speed + FX32_CONST(7);
    m_speed.y = 0;
    m_angle.y = m_eating_player->m_angle.y;
    m_prev_angle.y = m_angle.y;
    m_pos = m_eating_player->m_pos;
    m_pos.x += FX_MUL(FX_SinIdx((u16)m_angle.y >> 4), FX32_CONST(90));
    m_pos.y += FX32_CONST(80);
    m_pos.z += FX_MUL(FX_CosIdx((u16)m_angle.y >> 4), FX32_CONST(90));
    FxVec3 v(m_eating_player->m_pos.x, m_eating_player->m_pos.y + FX32_CONST(80), m_eating_player->m_pos.z);
    detect_raycast_clsn(v, m_pos, 1);
    m_eating_player = 0;
    m_with_mesh_clsn.set_lim_mov_flag();
    m_state = STATE_SPIT;
    return 1;
}

int daSpd_c::st_spit_main()
{
    d_bg_ch_actr_update_discrete_no_lava_veneer(&m_with_mesh_clsn);
    m_angle.x = m_angle.x + DEG(22.5);
    if (m_with_mesh_clsn.just_hit_ground()) {
        if (m_with_mesh_clsn.get_floor_result()->surface.clps.get_surface_type() == SURFACE_TYPE_DEATH_PIT) {
            kill_with_coins();
        } else {
            m_speed.y = (m_speed.y * -SPD_SPIT_BOUNCE_PERCENT) / SPD_PERCENT;
        }
    } else if (m_with_mesh_clsn.is_on_ground()) {
        m_speed.y = 0;
        m_with_mesh_clsn.clear_lim_mov_flag();
        m_flags |= MFLAG_CLIP_BEHAVIOR;
        short heading = m_prev_angle.y;
        m_angle.x = 0;
        m_angle.y = heading;
        m_angle.z = 0;
        set_state(STATE_WALK);
    }
    update_pos(&md_cc_ac_c);
    check_interactions();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

int daSpd_c::st_knocked_away_init()
{
    Audio::play_bank0(NCS_SE_PT_HIT_S, m_cam_space_pos);
    m_flags &= ~MFLAG_CLIP_BEHAVIOR;
    m_horz_speed = FX32_CONST(10);
    m_speed.y = FX32_CONST(40);
    m_timer = SPD_ST_KNOCKED_AWAY_INIT_TIMER_FRAMES;
    m_anm_model.set_anim((BCAFile*)g_spider_walk_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.speed = FX32_CONST(4);
    int y_offset1 = on_aimed_at_with_egg();
    ParticleFx::EffectSystem::new_simple(PTCL_KNOCK_AWAY_A, m_pos.x, m_pos.y + y_offset1, m_pos.z);
    int y_offset2 = on_aimed_at_with_egg();
    ParticleFx::EffectSystem::new_simple(PTCL_KNOCK_AWAY_B, m_pos.x, m_pos.y + y_offset2, m_pos.z);
    m_state = STATE_KNOCKED_AWAY;
    return 1;
}

int daSpd_c::st_knocked_away_main()
{
    m_angle.x = m_angle.x - DEG(22.5);
    m_anm_model.advance();
    update_pos(&md_cc_ac_c);
    d_bg_ch_actr_update_discrete_no_lava_veneer(&m_with_mesh_clsn);
    if (m_with_mesh_clsn.just_hit_ground() != 0 || m_timer == 0)
        kill_with_coins();
    return 1;
}

void daSpd_c::update_model_and_shadow()
{
    if (is_in_yoshi_mouth(this)) {
        if (m_state == STATE_WAIT)
            return;
    }

    matrix4_x3_from_rotation_y(&m_anm_model.mat4x3, m_angle.y);
    m_anm_model.mat4x3.t.x = m_pos.x >> 3;
    m_anm_model.mat4x3.t.y = m_pos.y >> 3;
    m_anm_model.mat4x3.t.z = m_pos.z >> 3;

    if (m_angle.x != 0) {
        g_scratch_mtx = m_anm_model.mat4x3;
        int y1 = on_aimed_at_with_egg() >> 3;
        matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, 0, y1, 0);
        matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_angle.x);
        int y2 = (-on_aimed_at_with_egg()) >> 3;
        matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, 0, y2, 0);
        m_anm_model.mat4x3 = g_scratch_mtx;
    }

    m_shadow_mtx.t.x = m_pos.x >> 3;
    m_shadow_mtx.t.y = m_pos.y >> 3;
    m_shadow_mtx.t.z = m_pos.z >> 3;

    int dh = (m_state == STATE_KNOCKED_AWAY) ? FX32_CONST(400) : FX32_CONST(200);
    drop_shadow_rad_height(m_shadow_model, m_shadow_mtx, FX32_CONST(160), dh, SPD_SHADOW_ALPHA);
}

void daSpd_c::kill_with_coins()
{
    FxVec3 v;
    v.x = m_pos.x;
    v.y = m_pos.y;
    v.z = m_pos.z;
    spawn_coins(v, m_coin_count, FX32_CONST(15), 0);
    poof_dust();
    play_bank3_sound_at_position(NCS_SE_SCT_ENEMYDOWN, &m_cam_space_pos);
    if (create_param) {
        m_coin_count = 0;
        set_state(STATE_WAIT);
        return;
    }
    mark_for_destruction();
}

void daSpd_c::check_interactions()
{
    daPly_c* hitPlayer;
    int b;

    if (find_egg(md_cc_ac_c) != 0) {
        Audio::play_bank0(NCS_SE_PT_HIT_S, m_cam_space_pos);
        kill_with_coins();
        return;
    }

    {
        unsigned int id = md_cc_ac_c.other_owner;
        if (id == 0)
            return;
        hitPlayer = (daPly_c*)dActor_c::find_with_id(id);
    }
    if (hitPlayer == 0)
        return;

    b = (hitPlayer->actor_id_value == ACTOR_PLAYER);
    if (b == 0)
        return;

    b = ((m_flags & MFLAG_YOSHI_MOUTH_A) != 0);
    if (b != 0) {
        set_state(STATE_EATEN);
        return;
    }

    if ((md_cc_ac_c.hit_flags & SPD_HIT_MASK) || hitPlayer->is_on_shell() != 0
        || hitPlayer->m_is_metal != 0) {
        Audio::play_bank0(NCS_SE_PT_HIT_S, m_cam_space_pos);
        kill_with_coins();
        return;
    }

    if (md_cc_ac_c.hit_flags & DCC_MEGA_CHARACTER) {
        m_prev_angle.y = vec3_horz_angle(&hitPlayer->m_pos, &m_pos);
        m_angle.y = (short)(m_prev_angle.y + DEG(180));
        hitPlayer->inc_mega_kill_count();
        set_state(STATE_KNOCKED_AWAY);
        return;
    }

    if (jumped_on_by_player(md_cc_ac_c, *hitPlayer) != 0) {
        hitPlayer->bounce_off(FX32_CONST(40));
        kill_with_coins();
        return;
    }

    if (m_state == STATE_SPIT)
        return;

    {
        FxVec3 v;
        v.x = m_pos.x;
        v.y = m_pos.y;
        v.z = m_pos.z;
        if (hitPlayer->hurt(v, 1, FX32_CONST(12), 1, 0, 1) != 0)
            set_state(STATE_RECOIL);
    }
}

void daSpd_c::update_clsn_stop_at_ledge(dBgCh_Actr* w)
{
    d_bg_ch_actr_update_discrete_no_lava_veneer(w);
    if (w->is_on_ground()) {
        dBgCh_Gnd rc;
        FxVec3 pos(m_pos.x, m_pos.y + FX32_CONST(30), m_pos.z);
        rc.set_obj_and_pos(pos, this);
        if (!rc.detect_clsn() || rc.clsn_y < m_pos.y - FX32_CONST(50)) {
            m_horz_speed = 0;
            m_pos.x = m_prev_pos.x;
            m_pos.y = m_prev_pos.y;
            m_pos.z = m_prev_pos.z;
        } else {
            FxVec3 normal;
            w->get_floor_result()->surface.copy_normal_to(normal);
            if (normal.y != 0) {
                m_speed.y
                        = -(FX_Div(FX_MUL(normal.x, m_speed.x) + FX_MUL(normal.z, m_speed.z), normal.y)
                            + FX32_CONST(8));
            }
        }
    }
    if (w->is_on_wall()) {
        FxVec3 wall_normal;
        w->get_wall_result()->surface.copy_normal_to(wall_normal);
    }
}

void daSpd_c::try_leap_at_player()
{
    dActor_c* p;
    fx32 d;
    short ang;
    if (m_timer != 0)
        return;
    p = (dActor_c*)closest_non_vanish_player();
    if (p == 0)
        return;
    d = vec3_dist(&m_pos, &p->m_pos);
    if (d > FX32_CONST(1500))
        return;
    ang = vec3_horz_angle(&m_pos, &p->m_pos);
    if (angle_delta(ang, m_angle.y) > DEG(1.65))
        return;
    m_leap_dist = d;
    m_leap_angle = ang;
    set_state(STATE_LEAP);
}

int daSpd_c::on_aimed_at_with_egg()
{
    return FX32_CONST(50);
}

int daSpd_c::on_yoshi_try_eat()
{
    return YOSHI_EAT_HOLD;
}
