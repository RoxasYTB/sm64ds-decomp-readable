enum DaGmchCAssetId {
    ASSET_GAMAGUCHI_BMD = 0x02fd,
    ASSET_GAMAGUCHI_JUMP_BCA = 0x02fe,
    ASSET_GAMAGUCHI_JUMP_END_BCA = 0x02ff,
    ASSET_GAMAGUCHI_WALK_BCA = 0x0300,
    ASSET_GAMAGUCHI_WALK_END_BCA = 0x0301
};

#define GMCH_STATE_HIDDEN 0
#define GMCH_STATE_WALK 1
#define GMCH_STATE_WALK_END 2
#define GMCH_STATE_HOP 3
#define GMCH_STATE_HOP_END 4
#define GMCH_STATE_RETURN_HOME 5
#define GMCH_STATE_EATEN 6
#define GMCH_STATE_SPAT_OUT 7
#define GMCH_STATE_KNOCKED_AWAY 8

#define GMCH_HIDDEN_PHASE_SINK 0
#define GMCH_HIDDEN_PHASE_WAIT_PLAYER 1
#define GMCH_HIDDEN_PHASE_RISE 2

#pragma defer_codegen off

#include "base_types.h"
#include "engine/math/approach.h"
#include "nitro/fx/fx_coprocessor.h"
#include "game/game_common.h"
#include "game/actors/enemy/moneybag.h"
#include "engine/collision/terrain_query_ground.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/model/model_simple.h"
#include "engine/animation/frame_control.h"
#include "engine/file/shared_file_ref.h"
#include "game/actor/spawn_params.h"
#include "nitro/fx/fx_types.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define MFLAG_CLIP_BEHAVIOR 0x1

#define GMCH_HOP_CHANCE 7
#define GMCH_DEATH_COINS 5
#define GMCH_EGG_COINS 5
#define GMCH_HURT_HIT_MASK 0x66fe0
#define GMCH_HIT_MASK 0x6eff0
#define GMCH_FLAGS_BASE 0x10000000
#define GMCH_OPACITY_LEVELS 0x20
#define GMCH_OPACITY_FULL 0x1f
#define GMCH_SUNK_LEVEL 1
#define GMCH_FADE_STEP 2
#define GMCH_SHADOW_ALPHA 0xf
#define GMCH_HOP_FRAMES 45
#define GMCH_BOUNCE_PERCENT 60
#define GMCH_WALK_STEP_FRAME 7
#define GMCH_WANDER_FRAMES 120
#define GMCH_NUM_ANIMS 4

enum {
    ACTOR_PLAYER = 191
};

enum {
    MFLAG_YOSHI_MOUTH_A = 0x20000,
    MFLAG_YOSHI_MOUTH_B = 0x40000
};

enum {
    HIT_MEGA_CHARACTER = 0x10
};

typedef void (daGmch_c::*state_fn)();

typedef int (daGmch_c::*state_pmf)();
struct StatePair {
    state_pmf enter, update;
};

extern SharedFileRef* const s_gamaguchi_animation_files[4];

struct GmchDrawReg {
    GmchDrawReg(FxVec3& v)
    {
        v.x = 0;
        v.y = FX32_CONST(2);
        v.z = 0;
    }
};

daGmch_c::~daGmch_c()
{ }

int daGmch_c::on_yoshi_try_eat()
{
    return YOSHI_EAT_HOLD;
}

int daGmch_c::on_aimed_at_with_egg()
{
    return FX32_CONST(57.5);
}

void daGmch_c::choose_next_state()
{
    extern int g_actor_rng;

    fx32 dist_c;
    fx32 dist;
    int cur_state;

    dist_c = dist_to_c_player();
    dist = vec3_dist(&m_pos, &m_spawn_pos);
    if (dist > FX32_CONST(1500)) {
        m_next_state = GMCH_STATE_RETURN_HOME;
    } else if (dist_c > FX32_CONST(1000)) {
        m_next_state = GMCH_STATE_HIDDEN;
    } else if (dist_c < FX32_CONST(500)) {
        m_next_state = GMCH_STATE_HOP;
    } else {
        if ((unsigned int)random_int_internal(&g_actor_rng) % 10 < GMCH_HOP_CHANCE)
            m_next_state = GMCH_STATE_HOP;
        else
            m_next_state = GMCH_STATE_WALK;

        if (m_state_index == GMCH_STATE_WALK && m_next_state == GMCH_STATE_WALK) {
            choose_next_state();
            return;
        }
    }

    cur_state = m_state_index;
    if (cur_state == GMCH_STATE_WALK && m_next_state != GMCH_STATE_WALK) {
        set_state(GMCH_STATE_WALK_END);
        return;
    }
    if (cur_state == GMCH_STATE_HOP && m_next_state != GMCH_STATE_HOP) {
        set_state(GMCH_STATE_HOP_END);
        return;
    }
    set_state(m_next_state);
}

void daGmch_c::spawn_coins_and_die()
{
    FxVec3 coin_pos;
    coin_pos.x = m_pos.x;
    coin_pos.y = m_pos.y;
    coin_pos.z = m_pos.z;
    spawn_coins(coin_pos, GMCH_DEATH_COINS, FX32_CONST(15), 0);
    poof_dust();
    kill_and_track_in_death_table();
}

void daGmch_c::check_player_contact()
{
    daPly_c* player;
    int cmp;

    if (find_egg(md_cc_ac_c) != 0) {
        Audio::play_bank0(NCS_SE_PT_HIT_S, m_cam_space_pos);
        spawn_coins_and_die();
        return;
    }

    {
        unsigned int otherID = md_cc_ac_c.other_owner;
        if (otherID == 0)
            return;
        player = (daPly_c*)dActor_c::find_with_id(otherID);
    }
    if (player == 0)
        return;

    cmp = (player->actor_id_value == ACTOR_PLAYER);
    if (cmp == 0)
        return;

    cmp = ((m_flags & MFLAG_YOSHI_MOUTH_A) != 0);
    if (cmp != 0) {
        set_state(GMCH_STATE_EATEN);
        return;
    }

    if ((md_cc_ac_c.hit_flags & GMCH_HURT_HIT_MASK) || player->is_on_shell() != 0
        || player->m_is_metal != 0) {
        Audio::play_bank0(NCS_SE_PT_HIT_S, m_cam_space_pos);
        spawn_coins_and_die();
        return;
    }

    if (md_cc_ac_c.hit_flags & HIT_MEGA_CHARACTER) {
        m_prev_angle.y = vec3_horz_angle(&player->m_pos, &m_pos);
        m_angle.y = (m_prev_angle.y + DEG(180));
        player->inc_mega_kill_count();
        set_state(GMCH_STATE_KNOCKED_AWAY);
        return;
    }

    if (jumped_on_by_player(md_cc_ac_c, *player) != 0) {
        if (m_state_index == GMCH_STATE_HIDDEN)
            return;
        player->bounce_off(FX32_CONST(40));
        spawn_coins_and_die();
        return;
    }

    if (m_state_index == GMCH_STATE_SPAT_OUT)
        return;

    {
        FxVec3 hurt_pos;
        hurt_pos.x = m_pos.x;
        hurt_pos.y = m_pos.y;
        hurt_pos.z = m_pos.z;
        player->hurt(hurt_pos, 2, FX32_CONST(12), 1, 0, 1);
    }
}

void daGmch_c::apply_slope_to_vert_speed(dBgCh_Actr* clsn)
{
    FxVec3 floor_normal;
    FxVec3 wall_normal;
    clsn->update_discrete_no_lava2_veneer();
    if (clsn->is_on_ground()) {
        clsn->get_floor_result()->surface.copy_normal_to(floor_normal);
        if (floor_normal.y != 0) {
            s32 vel_x = m_speed.x;
            s32 vel_z = m_speed.z;
            int term_x = FX_MUL(floor_normal.x, vel_x);
            int term_z = FX_MUL(floor_normal.z, vel_z);
            int dot = term_x + term_z;
            int slope = FX_Div(dot, floor_normal.y);
            m_speed.y = -(slope + FX32_CONST(8));
        }
    }
    if (clsn->is_on_wall()) {
        clsn->get_wall_result()->surface.copy_normal_to(wall_normal);
    }
}

static inline int is_in_yoshi_mouth(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
}

void daGmch_c::update_draw_matrices()
{
    extern Mat4x3 g_scratch_mtx;
    extern FxVec3 s_gmch_draw_pivot;

    if (is_in_yoshi_mouth(this))
        return;

    matrix4_x3_from_rotation_y(&m_anm_model.mat4x3, m_angle.y);
    m_anm_model.mat4x3.t.x = m_pos.x >> 3;
    m_anm_model.mat4x3.t.y = m_pos.y >> 3;
    m_anm_model.mat4x3.t.z = m_pos.z >> 3;

    m_anm_model.apply_opacity(m_state, 0);

    if (m_angle.x != 0) {
        g_scratch_mtx = m_anm_model.mat4x3;
        int y1 = on_aimed_at_with_egg() >> 3;
        matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, 0, y1, 0);
        matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_angle.x);
        int y2 = (-on_aimed_at_with_egg()) >> 3;
        matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, 0, y2, 0);
        m_anm_model.mat4x3 = g_scratch_mtx;
    } else {
        g_scratch_mtx = m_anm_model.mat4x3;
        matrix4_x3_apply_in_place_to_translation(
                &g_scratch_mtx, s_gmch_draw_pivot.x, s_gmch_draw_pivot.y, s_gmch_draw_pivot.z
        );
        matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_spin_angle_y);
        m_model.mat4x3 = g_scratch_mtx;
    }

    m_model.apply_opacity((GMCH_OPACITY_LEVELS - m_state) & 0xff, 0);

    m_matrix.t.x = m_pos.x >> 3;
    m_matrix.t.y = m_pos.y >> 3;
    m_matrix.t.z = m_pos.z >> 3;

    int dh = (m_state_index == GMCH_STATE_KNOCKED_AWAY) ? FX32_CONST(600) : FX32_CONST(300);
    drop_shadow_rad_height(m_shadow_model, m_matrix, FX32_CONST(120), dh, GMCH_SHADOW_ALPHA);
}

int daGmch_c::update_knocked_away()
{
    m_angle.x = m_angle.x - DEG(22.5);
    m_anm_model.advance();
    update_pos(&md_cc_ac_c);
    m_with_mesh_clsn.update_discrete_no_lava2_veneer();
    if (m_with_mesh_clsn.just_hit_ground() != 0 || dec_if_above0_byte(&m_timer) == 0) {
        spawn_coins_and_die();
    }
    return 1;
}

int daGmch_c::enter_knocked_away()
{
    extern AnimationFileRef g_gamaguchi_walk_animation_file;

    Audio::play_bank0(NCS_SE_PT_HIT_S, m_cam_space_pos);
    m_flags &= ~MFLAG_CLIP_BEHAVIOR;
    m_horz_speed = FX32_CONST(10);
    m_speed.y = FX32_CONST(40);
    m_timer = GMCH_HOP_FRAMES;
    m_anm_model.set_anim((BCAFile*)g_gamaguchi_walk_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.speed = FX32_CONST(4);
    int y_offset1 = on_aimed_at_with_egg();
    ParticleFx::EffectSystem::new_simple(PTCL_KNOCK_AWAY_A, m_pos.x, m_pos.y + y_offset1, m_pos.z);
    int y_offset2 = on_aimed_at_with_egg();
    ParticleFx::EffectSystem::new_simple(PTCL_KNOCK_AWAY_B, m_pos.x, m_pos.y + y_offset2, m_pos.z);
    m_state_index = GMCH_STATE_KNOCKED_AWAY;
    return 1;
}

int daGmch_c::update_spat_out()
{
    m_with_mesh_clsn.update_discrete_no_lava2_veneer();
    m_angle.x = m_angle.x + DEG(22.5);
    if (m_with_mesh_clsn.just_hit_ground() != 0) {
        m_speed.y = m_speed.y * -GMCH_BOUNCE_PERCENT / 100;
    } else if (m_with_mesh_clsn.is_on_ground() != 0) {
        m_speed.y = 0;
        m_with_mesh_clsn.clear_lim_mov_flag();
        {
            short heading = m_prev_angle.y;
            m_angle.x = 0;
            m_angle.y = heading;
            m_angle.z = 0;
            choose_next_state();
        }
    }
    update_pos(&md_cc_ac_c);
    check_player_contact();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

int daGmch_c::enter_spat_out()
{
    FxVec3 ray_start;
    dActor_c* holder;
    s32* holder_pos;
    int zero;
    s16 holder_angle;
    int angle_idx;
    s16 trig;

    m_flags &= ~ACTOR_FLAG_SPAT_OUT;
    zero = 0;
    holder = m_eating_player;
    m_horz_speed = holder->m_horz_speed + FX32_CONST(7);
    m_speed.y = zero;
    holder = m_eating_player;
    holder_angle = holder->m_angle.y;
    m_angle.y = holder_angle;
    m_prev_angle.y = m_angle.y;

    holder = m_eating_player;
    holder_pos = &holder->m_pos.x;
    m_pos.x = holder_pos[0];
    m_pos.y = holder_pos[1];
    m_pos.z = holder_pos[2];

    angle_idx = ((u16)m_angle.y >> 4);
    trig = FX_SinIdx(angle_idx);
    m_pos.x = m_pos.x + FX_MUL(trig, FX32_CONST(80));
    m_pos.y = m_pos.y + FX32_CONST(80);
    angle_idx = ((u16)m_angle.y >> 4);
    trig = FX_CosIdx(angle_idx);
    m_pos.z = m_pos.z + FX_MUL(trig, FX32_CONST(80));

    holder = m_eating_player;
    {
        int y = holder->m_pos.y;
        int z = holder->m_pos.z;
        int y2 = y + FX32_CONST(20);
        int x = holder->m_pos.x;
        ray_start.x = x;
        ray_start.y = y2;
        ray_start.z = z;
    }

    detect_raycast_clsn(ray_start, m_pos, 1);
    m_eating_player = (daPly_c*)zero;
    m_with_mesh_clsn.set_lim_mov_flag();
    m_state_index = GMCH_STATE_SPAT_OUT;
    return 1;
}

int daGmch_c::update_eaten()
{
    int flag_set;
    flag_set = (m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
    if (flag_set) {
        s32* sv = &m_eating_player->m_pos.x;
        m_pos.x = sv[0];
        m_pos.y = sv[1];
        m_pos.z = sv[2];
    }
    flag_set = (m_flags & ACTOR_FLAG_SPAT_OUT) != 0;
    if (flag_set) {
        set_state(GMCH_STATE_SPAT_OUT);
    } else {
        flag_set = (m_flags & MFLAG_YOSHI_MOUTH_A) != 0;
        if (!flag_set) {
            flag_set = (m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
            if (!flag_set) {
                choose_next_state();
            }
        }
    }
    return 1;
}

int daGmch_c::enter_eaten()
{
    m_horz_speed = 0;
    md_cc_ac_c.clear();
    m_state_index = GMCH_STATE_EATEN;
    return 1;
}

int daGmch_c::update_return_home()
{
    fx32 dist_to_spawn = vec3_dist(&m_pos, &m_spawn_pos);
    if (dist_to_spawn < m_horz_speed) {
        m_angle.y = vec3_horz_angle(&m_pos, &m_spawn_pos);
        m_prev_angle.y = m_angle.y;
        m_horz_speed = dist_to_spawn;
    } else {
        approach_linear(m_angle.y, vec3_horz_angle(&m_pos, &m_spawn_pos), DEG(3.845));
        m_prev_angle.y = m_angle.y;
    }
    m_anm_model.advance();
    update_pos(&md_cc_ac_c);
    apply_slope_to_vert_speed(&m_with_mesh_clsn);
    check_player_contact();
    if (dist_to_spawn < FX32_CONST(10)) {
        choose_next_state();
    }
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

int daGmch_c::enter_return_home()
{
    extern AnimationFileRef g_gamaguchi_walk_animation_file;

    m_horz_speed = FX32_CONST(10);
    m_anm_model.set_anim((BCAFile*)g_gamaguchi_walk_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.speed = FX32_ONE;
    m_state_index = GMCH_STATE_RETURN_HOME;
    return 1;
}

int daGmch_c::update_hop_end()
{
    m_anm_model.advance();
    if (m_anm_model.finished()) {
        m_flags |= MFLAG_CLIP_BEHAVIOR;
        set_state(m_next_state);
    }
    check_player_contact();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

int daGmch_c::enter_hop_end()
{
    extern AnimationFileRef g_gamaguchi_jump_end_animation_file;

    m_anm_model.set_anim((BCAFile*)g_gamaguchi_jump_end_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    m_anm_model.speed = FX32_ONE;
    m_horz_speed = 0;
    m_state_index = GMCH_STATE_HOP_END;
    return 1;
}

int daGmch_c::update_hop()
{
    switch (m_phase) {
        case 0:
            if ((((unsigned int)m_anm_model.curr_frame) << 4) >> 16 == GMCH_WALK_STEP_FRAME) {
                m_horz_speed = FX32_CONST(18);
                m_speed.y = FX32_CONST(30);
                play_bank3_sound_at(NCS_SE_SCT_FLOG_JUMP, &m_cam_space_pos);
                m_phase++;
            }
            break;
        case 1:
            if (m_with_mesh_clsn.just_hit_ground()) {
                play_bank3_sound_at(NCS_SE_SCT_FLOG_DOWN, &m_cam_space_pos);
                choose_next_state();
            }
            break;
    }
    m_anm_model.advance();
    update_pos(&md_cc_ac_c);
    apply_slope_to_vert_speed(&m_with_mesh_clsn);
    check_player_contact();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

int daGmch_c::enter_hop()
{
    extern AnimationFileRef g_gamaguchi_jump_animation_file;
    extern int g_actor_rng[];

    m_flags &= ~MFLAG_CLIP_BEHAVIOR;
    m_anm_model.set_anim((BCAFile*)g_gamaguchi_jump_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    m_anm_model.curr_frame = 0;
    m_angle.y = (short)random_int_internal(g_actor_rng);
    m_prev_angle.y = m_angle.y;
    m_horz_speed = 0;
    m_phase = 0;
    m_state_index = GMCH_STATE_HOP;
    return 1;
}

int daGmch_c::update_walk_end()
{
    if (m_anm_model.finished()) {
        set_state(m_next_state);
    }
    m_anm_model.advance();
    check_player_contact();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

int daGmch_c::enter_walk_end()
{
    extern AnimationFileRef g_gamaguchi_walk_end_animation_file;

    m_anm_model.set_anim((BCAFile*)g_gamaguchi_walk_end_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    m_anm_model.speed = FX32_ONE;
    m_horz_speed = 0;
    m_state_index = GMCH_STATE_WALK_END;
    return 1;
}

int daGmch_c::update_walk()
{
    approach_linear(m_angle.y, m_target_angle_y, DEG(3.845));
    m_prev_angle.y = m_angle.y;
    update_pos(&md_cc_ac_c);
    apply_slope_to_vert_speed(&m_with_mesh_clsn);
    check_player_contact();
    m_anm_model.advance();
    if (dec_if_above0_byte(&m_timer) == 0) {
        choose_next_state();
    }
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

void daGmch_c::enter_walk()
{
    extern AnimationFileRef g_gamaguchi_walk_animation_file;
    extern int g_actor_rng[];

    m_anm_model.set_anim((BCAFile*)g_gamaguchi_walk_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.speed = FX32_ONE;
    m_horz_speed = FX32_CONST(10);
    m_target_angle_y = (short)random_int_internal(g_actor_rng);
    m_timer = (unsigned char)((unsigned int)random_int_internal(g_actor_rng) % GMCH_WANDER_FRAMES);
    m_state_index = GMCH_STATE_WALK;
}

int daGmch_c::update_hidden()
{
    switch (m_phase) {
        case GMCH_HIDDEN_PHASE_SINK:
            if (approach_linear2(m_state, GMCH_SUNK_LEVEL, GMCH_FADE_STEP) != 0) {
                md_cc_ac_c.init(this, FX32_CONST(75), FX32_CONST(115), DCC_ENEMY, 0);
                m_flags &= ~GMCH_FLAGS_BASE;
                m_phase++;
            }
            break;
        case GMCH_HIDDEN_PHASE_WAIT_PLAYER:
            if (dist_to_c_player() < FX32_CONST(500)) {
                m_flags |= GMCH_FLAGS_BASE;
                play_bank3_sound_at(NCS_SE_SCT_FLOG_APPEAR, &m_cam_space_pos);
                m_phase++;
            }
            break;
        case GMCH_HIDDEN_PHASE_RISE:
            if (approach_linear2(m_state, GMCH_OPACITY_FULL, GMCH_FADE_STEP) != 0) {
                md_cc_ac_c.init(this, FX32_CONST(75), FX32_CONST(115), DCC_ENEMY, GMCH_HIT_MASK);
                set_state(GMCH_STATE_HOP);
            }
            break;
    }

    {
        s16 spin = m_spin_angle_y;
        m_spin_angle_y = (s16)(spin + DEG(16.875));
    }
    check_player_contact();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

int daGmch_c::enter_hidden()
{
    extern AnimationFileRef g_gamaguchi_jump_end_animation_file;

    m_anm_model.set_anim((BCAFile*)g_gamaguchi_jump_end_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.speed = FX32_ONE;
    m_anm_model.curr_frame = FX32_CONST(6);
    m_phase = GMCH_HIDDEN_PHASE_SINK;
    m_state_index = GMCH_STATE_HIDDEN;
    return 1;
}

void daGmch_c::call_state_update()
{
    state_fn* p = ((state_fn*)m_state_pmf_pair) + 1;
    (this->*(*p))();
}

void daGmch_c::call_state_enter()
{
    state_fn* p = (state_fn*)m_state_pmf_pair;
    (this->*(*p))();
}

void daGmch_c::set_state(int n)
{
    extern StatePair s_gmch_states[GMCH_STATE_KNOCKED_AWAY + 1];

    m_state_pmf_pair = (void*)((int)&s_gmch_states + (n << 4));
    call_state_enter();
}

int daGmch_c::cleanup_resources()
{
    extern ModelFileRef g_gamaguchi_model_file;

    g_gamaguchi_model_file.release();
    for (int i = 0; i < GMCH_NUM_ANIMS; i++) {
        s_gamaguchi_animation_files[i]->release();
    }
    return 1;
}

void daGmch_c::on_pending_destroy()
{ }

int daGmch_c::render()
{
    bool in_mouth = m_flags & MFLAG_YOSHI_MOUTH_B;
    if (in_mouth != 0)
        return 1;
    if (m_state > 1) {
        m_anm_model.render(0);
    }
    if (m_state <= GMCH_OPACITY_FULL) {
        m_model.render(0);
    }
    return 1;
}

int daGmch_c::behavior()
{
    call_state_update();
    make_vanish_luigi_work(md_cc_ac_c);
    if (m_with_mesh_clsn.hit_anything() != 0) {
        if (m_with_mesh_clsn.touches_water() != 0) {
            spawn_coins_and_die();
        }
    }
    update_draw_matrices();
    return 1;
}

int daGmch_c::init_resources()
{
    extern ModelFileRef g_gamaguchi_model_file;
    extern ModelFileRef g_coin_yellow_poly32_model_file;

    FxVec3 pos;
    BMDFile* model_file = dExtSimpleModel_c::load_file(g_gamaguchi_model_file);
    m_anm_model.set_file(model_file, 1, 1);
    if (m_model.set_file((BMDFile*)g_coin_yellow_poly32_model_file.file_ptr, 1, 1) == 0)
        return 0;
    for (int i = 0; i < GMCH_NUM_ANIMS; i++)
        dExtFrameCtrl_c::load_file(*s_gamaguchi_animation_files[i]);
    if (m_shadow_model.init_cylinder() == 0)
        return 0;
    md_cc_ac_c.init(this, FX32_CONST(75), FX32_CONST(115), DCC_ENEMY, GMCH_HIT_MASK);
    m_with_mesh_clsn.init(this, FX32_CONST(75), FX32_CONST(75), 0, 0);
    m_with_mesh_clsn.start_detecting_water();
    set_state(GMCH_STATE_HIDDEN);
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    {
        int cur_y;
        pos.x = m_pos.x;
        cur_y = m_pos.y;
        pos.y = cur_y;
        pos.z = m_pos.z;
        pos.y = cur_y + FX32_CONST(20);
    }
    dBgCh_Gnd ground;
    ground.set_obj_and_pos(pos, 0);
    if (ground.detect_clsn())
        m_pos.y = ground.clsn_y;
    else
        m_pos.y = pos.y;
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;
    m_spawn_pos.x = m_pos.x;
    m_spawn_pos.y = m_pos.y;
    m_spawn_pos.z = m_pos.z;
    m_state = 1;
    m_matrix = g_identity_matrix4x3;
    update_draw_matrices();
    return 1;
}

void daGmch_c::on_turn_into_egg(daPly_c& player)
{
    if (player.is_collecting_cap())
        give_player_coins(player, GMCH_EGG_COINS, 0);
    else
        player.register_egg_coin_count(GMCH_EGG_COINS, 0, 0);
    kill_and_track_in_death_table();
}

daGmch_c* da_gmch_c_class_init(void)
{
    return new daGmch_c();
}

ModelFileRef g_gamaguchi_model_file(ASSET_GAMAGUCHI_BMD);
AnimationFileRef g_gamaguchi_walk_animation_file(ASSET_GAMAGUCHI_WALK_BCA);
AnimationFileRef g_gamaguchi_walk_end_animation_file(ASSET_GAMAGUCHI_WALK_END_BCA);
AnimationFileRef g_gamaguchi_jump_animation_file(ASSET_GAMAGUCHI_JUMP_BCA);
AnimationFileRef g_gamaguchi_jump_end_animation_file(ASSET_GAMAGUCHI_JUMP_END_BCA);

SharedFileRef* const s_gamaguchi_animation_files[4] = {
    &g_gamaguchi_walk_animation_file,
    &g_gamaguchi_walk_end_animation_file,
    &g_gamaguchi_jump_animation_file,
    &g_gamaguchi_jump_end_animation_file,
};

StatePair s_gmch_states[9] = {
    { &daGmch_c::enter_hidden, &daGmch_c::update_hidden },
    { (state_pmf)&daGmch_c::enter_walk, &daGmch_c::update_walk },
    { &daGmch_c::enter_walk_end, &daGmch_c::update_walk_end },
    { &daGmch_c::enter_hop, &daGmch_c::update_hop },
    { &daGmch_c::enter_hop_end, &daGmch_c::update_hop_end },
    { &daGmch_c::enter_return_home, &daGmch_c::update_return_home },
    { &daGmch_c::enter_eaten, &daGmch_c::update_eaten },
    { &daGmch_c::enter_spat_out, &daGmch_c::update_spat_out },
    { &daGmch_c::enter_knocked_away, &daGmch_c::update_knocked_away },
};

extern FxVec3 s_gmch_draw_pivot;
GmchDrawReg gmch_draw_reg(s_gmch_draw_pivot);
FxVec3 s_gmch_draw_pivot;

extern "C" SpawnInfo<daGmch_c> g_profile_gamaguchi
        = { da_gmch_c_class_init, 0x105, 0x77, 0x10000007, 0x3f000, 0x50000, 0x1000000, 0xa28000 };
