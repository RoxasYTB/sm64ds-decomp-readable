enum DaBasabasaCAssetId {
    ASSET_BASABASA_BMD = 0x0298,
    ASSET_BASABASA_FLY_BCA = 0x0299,
    ASSET_BASABASA_WAIT_BCA = 0x029a,
    ASSET_BASABASA_WAIT_BMD = 0x029b
};

#pragma defer_codegen off
#include "game/game_common.h"
#include "game/actors/enemy/swoop.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/course_random.h"
#include "audio/sound_ids.h"
#include "game/actor/enemy_defeat_ids.h"

#define MFLAG_CLIP_BEHAVIOR 0x1
#define MFLAG_CLIP_RENDER 0x2
#define MFLAG_OFF_SCREEN 0x8
#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_PLAYER 191

#define BASA_FLAGS_BASE 0x10000000
#define BASA_MIN_FLY_TIME 20
#define BASA_PERCH_TIME 100
#define BASA_APPROACH_RATE 0xa
#define BASA_ANG_STEP_SHIFT 0xc
#define BASA_FLY_TIME_MIN 50
#define BASA_TURN_STEP 0x500
#define BASA_LEVEL_PITCH 0x100
#define BASA_DROP_WAIT 100
#define BASA_DROP_TIME 25
#define BASA_DROP_TIME_HIGH 50
#define BASA_DROP_TIME_NEAR 20
#define BASA_POS_SHIFT 3
#define BASA_SHADOW_ALPHA 0xf
#define BASA_KILL_MODE 3
#define BASA_FLAP_FRAME_1 3
#define BASA_FLAP_FRAME_2 0xf
#define BASA_FLAP_FRAME_3 0x1b
#define BASA_HIT_FLAGS 0x7eff0

void play_bank3_sound_at_position(unsigned int id, const FxVec3* pos);

extern AnimationFileRef g_basabasa_fly_animation_file;
extern ModelFileRef g_basabasa_model_file;
extern AnimationFileRef g_basabasa_wait_animation_file;
extern ModelFileRef g_basabasa_wait_model_file;

extern daBasabasa_c::MachineState s_basabasa_chase_state;
extern daBasabasa_c::MachineState s_basabasa_return_state;
extern daBasabasa_c::MachineState s_perch_state;
extern daBasabasa_c::MachineState s_drop_state;

daBasabasa_c::~daBasabasa_c()
{ }

void daBasabasa_c::check_touch()
{
    daPly_c* p;
    int flags;
    int isPlayer;

    if (md_cc_ac_c.other_owner == 0)
        return;
    p = (daPly_c*)dActor_c::find_with_id(md_cc_ac_c.other_owner);
    if (p == 0)
        return;
    flags = md_cc_ac_c.hit_flags;
    if (flags & (DCC_DIVE | DCC_EGG)) {
        m_is_flying = 1;
        m_anm_model1.set_anim((BCAFile*)g_basabasa_fly_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
        m_death_state = ENEMY_DEATH_PUNCH;
        kill_by_attack(p, 0);
        play_bank3_sound_at_position(NCS_SE_SCT_BAT_DOWN, &m_cam_space_pos);
        return;
    }
    if (flags & DCC_MEGA_CHARACTER) {
        Vector316 v;
        v.x = DEG(-45);
        v.y = 0;
        v.z = 0;
        kill_by_invincible_char(v, *p, 0);
        play_bank3_sound_at_position(NCS_SE_SCT_BAT_DOWN, &m_cam_space_pos);
        return;
    }
    if (flags & DCC_FIRE) {
        m_death_state = ENEMY_DEATH_FIRE;
        m_is_flying = 1;
        m_anm_model1.set_anim((BCAFile*)g_basabasa_fly_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
        kill_by_attack(p, 0);
        play_bank3_sound_at_position(NCS_SE_SCT_BAT_DOWN, &m_cam_space_pos);
        return;
    }
    if (flags & (DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_EXPLOSION)) {
        m_is_flying = 1;
        m_anm_model1.set_anim((BCAFile*)g_basabasa_fly_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
        m_death_state = ENEMY_DEATH_KICK;
        kill_by_attack(p, 0);
        play_bank3_sound_at_position(NCS_SE_SCT_BAT_DOWN, &m_cam_space_pos);
        return;
    }
    if (flags & DCC_PUNCH) {
        m_is_flying = 1;
        m_anm_model1.set_anim((BCAFile*)g_basabasa_fly_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
        m_death_state = ENEMY_DEATH_PUNCH;
        kill_by_attack(p, 0);
        play_bank3_sound_at_position(NCS_SE_SCT_BAT_DOWN, &m_cam_space_pos);
        return;
    }
    if (flags & DCC_GROUND_POUND) {
        m_death_state = ENEMY_DEATH_STOMP;
        kill_by_attack(p, 0);
        play_bank3_sound_at_position(NCS_SE_SCT_BAT_DOWN, &m_cam_space_pos);
        return;
    }

    isPlayer = (p->actor_id_value == ACTOR_PLAYER);
    if (isPlayer == 0)
        return;

    if (bumped_underneath_by_player(*p) == 1 || p->is_on_shell() == 1 || p->m_is_metal == 1) {
        FxVec3 pos;
        small_poof_dust();
        kill_and_track_in_death_table();
        play_bank3_sound_at_position(NCS_SE_SCT_BAT_DOWN, &m_cam_space_pos);
        pos.x = m_pos.x;
        pos.y = m_pos.y;
        pos.z = m_pos.z;
        spawn_coins(pos, m_extra_coin_count + 1, FX32_CONST(10), 0);
        return;
    }

    if (jumped_on_by_player(md_cc_ac_c, *p) != 0) {
        p->bounce_off(FX32_CONST(40));
        m_death_state = ENEMY_DEATH_STOMP;
        kill_by_attack(p, 0);
        play_bank3_sound_at_position(NCS_SE_SCT_BAT_DOWN, &m_cam_space_pos);
        return;
    }
    FxVec3 pos;
    pos.x = m_pos.x;
    pos.y = m_pos.y;
    pos.z = m_pos.z;
    p->hurt(pos, 1, FX32_CONST(12), 1, 0, 1);
    if (m_current_state != &s_basabasa_chase_state)
        return;
    m_perch_timer = 0;
    set_state(&s_basabasa_return_state);
}

int daBasabasa_c::execute_return()
{
    FxVec3 v;
    v.x = 0;
    v.y = 0;
    v.z = 0;
    int dist = vec3_dist(&m_pos, &m_home_pos);
    if (dist > FX32_CONST(500) || m_with_mesh_clsn.is_on_wall() != 0) {
        m_target_angle_y = vec3_horz_angle(&m_pos, &m_home_pos);
        if (m_state_timer < BASA_MIN_FLY_TIME)
            m_state_timer = BASA_MIN_FLY_TIME;
    }
    if (dist < FX32_CONST(500) && (m_flags & MFLAG_OFF_SCREEN)) {
        m_perch_timer++;
        if (m_perch_timer > BASA_PERCH_TIME) {
            m_perch_timer = 0;
            m_flags |= MFLAG_CLIP_BEHAVIOR;
            m_prev_angle.x = DEG(-180);
            m_angle.x = m_prev_angle.x;
            m_pos.x = m_home_pos.x;
            m_pos.y = m_home_pos.y;
            m_pos.z = m_home_pos.z;
            m_speed.x = 0;
            m_speed.y = 0;
            m_speed.z = 0;
            set_state(&s_perch_state);
            return 1;
        }
    }

    approach_angle(&m_prev_angle.x, 0, BASA_APPROACH_RATE, DEG(2.8125), DEG(1.40625));
    approach_angle(&m_prev_angle.y, m_target_angle_y, BASA_APPROACH_RATE, DEG(2.8125), DEG(1.40625));
    v.z = FX32_CONST(10);
    matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
    MTX_MultVec43(&v, &g_scratch_mtx, &m_speed);
    if (m_state_timer == 0) {
        set_state(&s_basabasa_return_state);
    }
    return 1;
}

int daBasabasa_c::enter_return()
{
    unsigned int r;
    r = random_int_internal(&g_actor_rng.value);
    m_target_angle_y = ((r >> 8) & 0xf) << BASA_ANG_STEP_SHIFT;
    r = random_int_internal(&g_actor_rng.value);
    m_state_timer = ((r >> 8) & 0x1f) + BASA_FLY_TIME_MIN;
    play_bank3_sound_at_position(NCS_SE_SCT_BAT_VOICE, &m_cam_space_pos);
    m_anm_model1.speed = FX32_ONE;
    m_flags &= ~MFLAG_CLIP_BEHAVIOR;
    return 1;
}

int daBasabasa_c::execute_chase()
{
    FxVec3 v;
    v.x = 0;
    v.y = 0;
    v.z = 0;
    m_target_angle_y = horz_angle_to_c_player();
    approach_linear(m_prev_angle.y, m_target_angle_y, BASA_TURN_STEP);
    approach_linear(m_prev_angle.x, BASA_LEVEL_PITCH, BASA_TURN_STEP);
    v.z = FX32_CONST(10);
    matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
    matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_prev_angle.x);
    MTX_MultVec43(&v, &g_scratch_mtx, &m_speed);
    if (vec3_dist(&m_pos, &m_home_pos) > FX32_CONST(1500) || m_state_timer == 0) {
        m_perch_timer = 0;
        set_state(&s_basabasa_return_state);
    }
    return 1;
}

int daBasabasa_c::enter_chase()
{
    m_vert_accel = 0;
    m_is_flying = 1;
    m_flags = BASA_FLAGS_BASE | MFLAG_CLIP_BEHAVIOR | MFLAG_CLIP_RENDER;
    m_state_timer = BASA_DROP_WAIT;
    m_anm_model1.speed = FX32_CONST(2);
    m_anm_model1.set_anim((BCAFile*)g_basabasa_fly_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_target_angle_y = (((u32)random_int_internal(&g_actor_rng.value) >> 8) & 0xf) << BASA_ANG_STEP_SHIFT;
    return 1;
}

int daBasabasa_c::execute_drop()
{
    int floorY, pos_y;
    daPly_c* p;
    m_prev_angle.y += DEG(22.5);
    p = closest_player();
    pos_y = m_pos.y;
    floorY = pos_y - FX32_CONST(200);
    if (p != 0) {
        floorY = p->m_ground_y + FX32_CONST(80);
    }
    if (m_state_timer == 0 || floorY > pos_y) {
        set_state(&s_basabasa_chase_state);
    }
    return 1;
}

int daBasabasa_c::enter_drop()
{
    m_vert_accel = -FX32_CONST(1.0);
    m_terminal_velocity = -FX32_CONST(10);
    m_is_flying = 0;
    m_anm_model2.speed = 0;
    m_anm_model2.set_anim((BCAFile*)g_basabasa_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    FxVec3 vec(m_pos.x, m_pos.y + FX32_CONST(100), m_pos.z);
    m_state_timer = BASA_DROP_TIME;
    if (m_pos.y == FX32_CONST(2200))
        m_state_timer = BASA_DROP_TIME_HIGH;
    play_bank3_sound_at_position(NCS_SE_SCT_BAT_VOICE, &m_cam_space_pos);
    return 1;
}

int daBasabasa_c::execute_perch()
{
    daPly_c* p = closest_non_vanish_player();
    if (p) {
        FxVec3 v;
        int* q = &p->m_pos.x;
        v.x = q[0];
        v.y = q[1];
        v.z = q[2];
        if (vec3_dist(&m_pos, &v) < FX32_CONST(1000)) {
            m_state_timer = BASA_DROP_TIME_NEAR;
            set_state(&s_drop_state);
        }
    }
    return 1;
}

int daBasabasa_c::enter_perch()
{
    m_flags = MFLAG_CLIP_BEHAVIOR | MFLAG_CLIP_RENDER;
    m_is_flying = 0;
    m_anm_model2.speed = FX32_ONE;
    m_anm_model2.set_anim((BCAFile*)g_basabasa_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daBasabasa_c::set_state(MachineState* state)
{
    m_current_state = state;
    if (m_current_state->enter == 0)
        return 1;
    return (this->*m_current_state->enter)();
}

void daBasabasa_c::update_model_transform()
{
    FxVec3 v;
    vec3_asr(&v, &m_pos, BASA_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, v.x, v.y, v.z);
    matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    if (m_is_flying == 1) {
        m_anm_model1.mat4x3 = g_scratch_mtx;
    } else {
        m_anm_model2.mat4x3 = g_scratch_mtx;
    }
    matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x >> 3, (m_pos.y - FX32_CONST(24)) >> 3, m_pos.z >> 3);
    m_shadow_matrix = g_scratch_mtx;
    drop_shadow_rad_height(
            m_shadow_model, m_shadow_matrix, FX32_CONST(50), FX32_CONST(600), BASA_SHADOW_ALPHA
    );
}

int daBasabasa_c::cleanup_resources()
{
    g_basabasa_model_file.release();
    g_basabasa_wait_model_file.release();
    g_basabasa_fly_animation_file.release();
    g_basabasa_wait_animation_file.release();
    return 1;
}

void daBasabasa_c::on_pending_destroy()
{ }

int daBasabasa_c::render()
{
    int flag = (m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
    if (flag != 0)
        return 1;
    if (m_is_flying == 1) {
        m_anm_model1.render(0);
    } else {
        m_anm_model2.render(0);
    }
    return 1;
}

int daBasabasa_c::behavior()
{
    if (update_yoshi_eat(m_with_mesh_clsn) != 0) {
        md_cc_ac_c.clear();
        if (m_eaten_by_yoshi != 0) {
            if (m_spit_out_timer == 0) {
                md_cc_ac_c.refresh_frame();
            }
        }
        update_model_transform();
        return 1;
    }
    if (update_kill_by_invincible_char(m_with_mesh_clsn, m_anm_model1, BASA_KILL_MODE) != 0) {
        return 1;
    }
    if (m_death_state != ENEMY_DEATH_NONE) {
        update_death(m_with_mesh_clsn);
        update_model_transform();
        return 1;
    }
    dec_if_above0_short(&m_state_timer);
    if (m_current_state->execute != 0)
        (this->*m_current_state->execute)();
    if (m_current_state == &s_basabasa_chase_state || m_current_state == &s_basabasa_return_state) {
        if (m_anm_model1.will_hit_frame(BASA_FLAP_FRAME_1) != 0
            || m_anm_model1.will_hit_frame(BASA_FLAP_FRAME_2) != 0
            || m_anm_model1.will_hit_frame(BASA_FLAP_FRAME_3) != 0) {
            play_bank3_sound_at_position(NCS_SE_SCT_BAT_FLAP, &m_cam_space_pos);
        }
    }
    {
        int fall_speed = m_speed.y + m_vert_accel;
        int clamped = m_terminal_velocity;
        if (fall_speed >= clamped)
            clamped = fall_speed;
        int keep = m_speed.z;
        m_speed.y = clamped;
        m_speed.z = keep;
    }
    update_pos_with_only_speed(&md_cc_ac_c);
    update_wm_clsn(m_with_mesh_clsn, 0);
    m_angle.x = m_prev_angle.x;
    m_angle.y = m_prev_angle.y;
    m_angle.z = m_prev_angle.z;
    update_model_transform();
    if (m_is_flying == 1) {
        check_touch();
    }
    md_cc_ac_c.clear();
    {
        daPly_c* p = closest_player();
        if (p != 0 && p->m_is_vanish == 0) {
            md_cc_ac_c.refresh_frame();
        }
    }
    if (m_is_flying == 1) {
        m_anm_model1.advance();
    } else {
        m_anm_model2.advance();
    }
    return 1;
}

int daBasabasa_c::init_resources()
{
    m_anm_model1.set_file(dExtSimpleModel_c::load_file(g_basabasa_model_file), 1, -1);
    m_anm_model2.set_file(dExtSimpleModel_c::load_file(g_basabasa_wait_model_file), 1, -1);
    m_shadow_model.init_cylinder();
    dExtFrameCtrl_c::load_file(g_basabasa_fly_animation_file);
    dExtFrameCtrl_c::load_file(g_basabasa_wait_animation_file);
    m_terminal_velocity = -FX32_CONST(10);
    md_cc_ac_c.init(this, FX32_CONST(40), FX32_CONST(40), DCC_ENEMY, BASA_HIT_FLAGS);
    m_angle.y = m_prev_angle.y;
    m_prev_angle.x = DEG(-180);
    m_angle.x = m_prev_angle.x;
    m_is_flying = 0;
    m_anm_model1.speed = FX32_ONE;
    m_anm_model2.speed = FX32_ONE;
    m_with_mesh_clsn.init(this, FX32_CONST(40), FX32_CONST(30), 0, 0);
    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;
    m_coin_type = ENEMY_COIN_PLAIN;
    set_state(&s_perch_state);
    return 1;
}

s32 daBasabasa_c::on_aimed_at_with_egg()
{
    return 0;
}

void daBasabasa_c::on_turn_into_egg(daPly_c& player)
{
    give_player_coins(player, (unsigned char)(m_extra_coin_count + 1), 0);
    kill_and_track_in_death_table();
}

s32 daBasabasa_c::on_yoshi_try_eat()
{
    return YOSHI_EAT_SWALLOW;
}

daBasabasa_c* da_basabasa_c_class_init()
{
    return new daBasabasa_c();
}

ModelFileRef g_basabasa_model_file(ASSET_BASABASA_BMD);
ModelFileRef g_basabasa_wait_model_file(ASSET_BASABASA_WAIT_BMD);
AnimationFileRef g_basabasa_fly_animation_file(ASSET_BASABASA_FLY_BCA);
AnimationFileRef g_basabasa_wait_animation_file(ASSET_BASABASA_WAIT_BCA);
daBasabasa_c::MachineState s_perch_state = { &daBasabasa_c::enter_perch, &daBasabasa_c::execute_perch };
daBasabasa_c::MachineState s_drop_state = { &daBasabasa_c::enter_drop, &daBasabasa_c::execute_drop };
daBasabasa_c::MachineState s_basabasa_chase_state = { &daBasabasa_c::enter_chase, &daBasabasa_c::execute_chase };
daBasabasa_c::MachineState s_basabasa_return_state = { &daBasabasa_c::enter_return, &daBasabasa_c::execute_return };
