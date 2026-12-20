enum DaRNkCAssetId {
    ASSET_NOKONOKO_BMD = 0x03ba,
    ASSET_NOKONOKO_JUMP_ED_BCA = 0x03be,
    ASSET_NOKONOKO_JUMP_ST_BCA = 0x03bf,
    ASSET_NOKONOKO_WAIT1_BCA = 0x03c2,
    ASSET_NOKONOKO_WAIT2_BCA = 0x03c3,
    ASSET_NOKONOKO_WALK_BCA = 0x03c4,
    ASSET_NOKONOKO_WALK_ED_BCA = 0x03c5,
    ASSET_NOKONOKO_WALK_ST_BCA = 0x03c6
};

#include "game/actors/npc/koopa_the_quick.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "game/actors/npc/koopa_race_flag.h"
#include "game/actors/object/rolling_iron_ball.h"
#include "game/player/player_actor.h"
#include "base_types.h"
#include "game/game_common.h"
#include "game/stage/course_timer.h"
#include "engine/file/shared_file_ref.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "audio/sound_player.h"
#include "engine/math/approach.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"
#include "game/player/player_dialog_ids.h"

#define R_NK_PARAM_PATH_ID_MASK 0xf
#define R_NK_STAR_MARKER_TYPE 2
#define R_NK_MODEL_SCALE 0x14cc
#define R_NK_JUMP_POINT_MASK 0x3f
#define R_NK_NO_JUMP_POINT 0xff
#define R_NK_STAR_ID_MASK 0xf
#define R_NK_CHOICE_NO 2
#define R_NK_RELEASE_DELAY_FRAMES 90
#define R_NK_SLOPE_GAIN 7
#define R_NK_SPEED_MUL_NORMAL 4
#define R_NK_SPEED_MUL_ALT_LEVEL 6
#define R_NK_SPEED_MUL_CATCH_UP 8
#define R_NK_ACCEL_UNIT FX32_CONST(0.1)
#define R_NK_STAR_SPAWN_MODE 4
#define R_NK_BALL_SPEED_MARGIN FX32_CONST(0.7)
#define R_NK_FOOT_A_FIRST 2
#define R_NK_FOOT_A_LAST 8
#define R_NK_FOOT_B_FIRST 0x13
#define R_NK_FOOT_B_LAST 0x19
#define R_NK_FOOTSTEP_SIDE_OFFSET 30

#define R_NK_STATE_SHOW_INIT_TEXT_STATE_TIMER_FRAMES 60
#define R_NK_STATE_AFTER_RACE_STATE_TIMER_FRAMES 60

#define R_NK_POS_SHIFT 3

#define R_NK_SHADOW_ALPHA 15

#define INIT_TEXT_STEP_TURN 0
#define INIT_TEXT_STEP_START_TALK 1
#define INIT_TEXT_STEP_TALK 2

#define RACE_STEP_RELEASE_PLAYER 0
#define RACE_STEP_WAIT_TALK_END 1
#define RACE_STEP_RUN 2
#define RACE_STEP_JUMP 3

#define AFTER_RACE_STEP_WAIT 0
#define AFTER_RACE_STEP_TURN 1
#define AFTER_RACE_STEP_RESULT_MESSAGE 2
#define AFTER_RACE_STEP_WAIT_RESULT_END 3
#define AFTER_RACE_STEP_IDLE 4
#define AFTER_RACE_STEP_WAIT_TALK_START 5
#define AFTER_RACE_STEP_TURN_TO_PLAYER 6
#define AFTER_RACE_STEP_CHAT_MESSAGE 7
#define AFTER_RACE_STEP_WAIT_CHAT_END 8

namespace CoreLib {
s16 atan2(s32, s32);
}

enum {
    RACE_FLAG_ACTOR_ID = 0xcd,
    IRON_BALL_ACTOR_ID = 0xdc
};

enum {
    MSG_OFFER_NOT_MARIO = 0x9e,
    MSG_OFFER = 0x91,
    MSG_OFFER_ALT_LEVEL = 0xc4,
    MSG_RESULT_KOOPA_FIRST = 0x14d,
    MSG_RESULT_CANNON = 0x14c,
    MSG_RESULT_PLAYER_FIRST = 0x92,
    MSG_RESULT_ALT_LEVEL = 0xc5,
    MSG_RESULT_NOT_MARIO = 0x9f,
    MSG_CHAT_MARIO = 0xa0,
    MSG_CHAT_NOT_MARIO = 0xa1
};

enum {
    ALT_LEVEL_ID = 0x18
};

enum {
    SFX_FOOTSTEP = 0xe4,
    SFX_TURN_TO_TALK = 0xec,

    SFX4_D = 0x4d,
    MUSIC_RACE = 0x41
};

enum {
    START_TALK_DIST = 0xc8000,
    CHAT_DIST = 0x190000,
    BALL_AHEAD_RANGE = 0x190000,
    BALL_BEHIND_RANGE = 0x12c000,
    CATCH_UP_DIST = 0x7d0000,
    MSG_ANCHOR_HEIGHT = 0xc8000,
    DUST_HEIGHT = 0x28000,
    STAR_SPAWN_HEIGHT = 0x64000
};

enum {
    TURN_STEP = 0x800
};

enum {
    kAnimLoop = 0,
    kAnimPlayOnce = 0x40000000
};

typedef void (daRNk_c::*state_func)();

#define ANIM_IDLE      (gda_r_nk_nokonoko_wait1_animation_file.file_ptr)
#define ANIM_TALK      (gda_r_nk_nokonoko_wait2_animation_file.file_ptr)
#define ANIM_RUN_START (g_r_nk_nokonoko_walk_st_animation_file.file_ptr)
#define ANIM_RUN       (g_r_nk_nokonoko_walk_animation_file.file_ptr)
#define ANIM_JUMP      (g_nokonoko_jump_st_animation_file.file_ptr)
#define ANIM_LAND      (g_nokonoko_jump_ed_animation_file.file_ptr)
#define ANIM_BRAKE     (gda_r_nk_nokonoko_walk_ed_animation_file.file_ptr)

#define SET_ANIM(this, bca, flags) \
    (this)->m_anm_model.set_anim((BCAFile *)(bca), (flags), 0x1000, 0)

enum {
    PATH_DONE = -1,
    PATH_TRAVELLING = 0,
    PATH_NODE_REACHED = 1
};

enum {
    BALL_BEHIND_STOP_AND_JUMP = -1,
    BALL_NONE = 0,
    BALL_AHEAD_JUMP = 1
};

extern state_func s_r_nk_states[6];

extern "C" unsigned int sound_play_bank3_2_d(unsigned int id);
extern signed char g_current_sublevel;
extern u8 g_show_race_timer;
void play_bank3_sound_at_position(u32 a, const FxVec3* b);
extern u8 g_msg_choice_result;
extern CourseTimer g_race_timer;

extern ModelFileRef gda_r_nk_nokonoko_model_file;
extern AnimationFileRef g_r_nk_nokonoko_walk_st_animation_file;
extern AnimationFileRef g_r_nk_nokonoko_walk_animation_file;
extern AnimationFileRef gda_r_nk_nokonoko_walk_ed_animation_file;
extern AnimationFileRef gda_r_nk_nokonoko_wait1_animation_file;
extern AnimationFileRef gda_r_nk_nokonoko_wait2_animation_file;
extern AnimationFileRef g_nokonoko_jump_st_animation_file;
extern AnimationFileRef g_nokonoko_jump_ed_animation_file;

int* da_r_nk_c_class_init(void)
{
    return (int*)new daRNk_c;
}

int daRNk_c::init_resources()
{
    dExtSimpleModel_c::load_file(gda_r_nk_nokonoko_model_file);
    dExtFrameCtrl_c::load_file(g_r_nk_nokonoko_walk_st_animation_file);
    dExtFrameCtrl_c::load_file(g_r_nk_nokonoko_walk_animation_file);
    dExtFrameCtrl_c::load_file(gda_r_nk_nokonoko_walk_ed_animation_file);
    dExtFrameCtrl_c::load_file(gda_r_nk_nokonoko_wait1_animation_file);
    dExtFrameCtrl_c::load_file(gda_r_nk_nokonoko_wait2_animation_file);
    dExtFrameCtrl_c::load_file(g_nokonoko_jump_st_animation_file);
    dExtFrameCtrl_c::load_file(g_nokonoko_jump_ed_animation_file);
    if (m_anm_model.set_file((BMDFile*)gda_r_nk_nokonoko_model_file.file_ptr, 1, -1) == 0)
        return 0;
    if (m_shadow_model.init_cylinder() == 0)
        return 0;
    SET_ANIM(this, ANIM_IDLE, kAnimLoop);
    m_scale.x = R_NK_MODEL_SCALE;
    m_scale.y = R_NK_MODEL_SCALE;
    m_scale.z = R_NK_MODEL_SCALE;
    md_cc_ac_c.init(this, FX32_CONST(120), FX32_CONST(300), DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT, 0);
    m_state = STATE_WAIT_FOR_PLAYER;
    m_unused_angle = 0;
    m_has_finished = 0;
    m_spawn_pos.x = m_pos.x;
    m_spawn_pos.y = m_pos.y;
    m_spawn_pos.z = m_pos.z;
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    m_with_mesh_clsn.init(this, FX32_CONST(120), FX32_CONST(120), 0, 0);
    m_path_ptr.from_id(create_param & R_NK_PARAM_PATH_ID_MASK);
    m_num_path_pts = m_path_ptr.count_points();
    m_cur_path_pt = 0;
    m_prev_path_pt.x = m_pos.x;
    m_prev_path_pt.y = m_pos.y;
    m_prev_path_pt.z = m_pos.z;
    m_path_ptr.get_node(m_path_target, m_cur_path_pt);
    m_has_player_used_cannon = 0;
    m_path_pt_to_jump_at1 = ((create_param >> 4) + 1) & R_NK_JUMP_POINT_MASK;
    m_path_pt_to_jump_at2 = ((create_param >> 10) + 1) & R_NK_JUMP_POINT_MASK;
    if (m_path_pt_to_jump_at1 <= 1)
        m_path_pt_to_jump_at1 = R_NK_NO_JUMP_POINT;
    if (m_path_pt_to_jump_at2 <= 1)
        m_path_pt_to_jump_at2 = R_NK_NO_JUMP_POINT;
    mStarID = m_angle.x & R_NK_STAR_ID_MASK;
    m_tracked_star = track_star(mStarID, R_NK_STAR_MARKER_TYPE);
    m_flag_id = 0;
    m_player = 0;
    m_is_racing = 0;
    m_is_talking_to_mario = 0;
    return 1;
}

int daRNk_c::cleanup_resources()
{
    gda_r_nk_nokonoko_model_file.release();
    g_r_nk_nokonoko_walk_st_animation_file.release();
    g_r_nk_nokonoko_walk_animation_file.release();
    gda_r_nk_nokonoko_walk_ed_animation_file.release();
    gda_r_nk_nokonoko_wait1_animation_file.release();
    gda_r_nk_nokonoko_wait2_animation_file.release();
    g_nokonoko_jump_st_animation_file.release();
    g_nokonoko_jump_ed_animation_file.release();
    if (m_is_racing)
        Audio::stop_loaded_music_layer2();
    return 1;
}

int daRNk_c::behavior()
{
    state_func* states = s_r_nk_states;
    (this->*states[m_state])();
    m_anm_model.advance();
    m_angle.y = m_prev_angle.y;
    update_pos(&md_cc_ac_c);
    update_wm_clsn(m_with_mesh_clsn, 0);
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    update_model_and_shadow();
    return 1;
}

int daRNk_c::render()
{
    m_anm_model.hide_material(0, 1);
    m_anm_model.render(&m_scale);
    return 1;
}

void daRNk_c::update_model_and_shadow()
{
    struct FxVec3 v;
    vec3_asr(&v, &this->m_pos, R_NK_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, v.x, v.y, v.z);
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, this->m_angle.y);
    this->m_anm_model.mat4x3 = g_scratch_mtx;
    drop_shadow_rad_height(
            this->m_shadow_model,
            this->m_anm_model.mat4x3,
            FX32_CONST(160),
            FX32_CONST(160),
            R_NK_SHADOW_ALPHA
    );
}

void daRNk_c::state_wait_before_race()
{
    unsigned short val;
    struct FxVec3 v;
    daRFlag_c* flag;
    struct FxVec3* sp;

    val = this->m_state_timer;
    if (val != 0) {
        this->m_state_timer = val - 1;
        return;
    }

    this->m_player = this->closest_player();
    if (this->m_player == 0)
        return;

    sp = &this->m_player->m_pos;
    v.x = sp->x;
    v.y = sp->y;
    v.z = sp->z;

    if (vec3_dist(&this->m_pos, &v) >= START_TALK_DIST)
        return;

    if (this->m_player->start_talk(*this, true) == 0)
        return;

    flag = (daRFlag_c*)dActor_c::find_with_actor_id(RACE_FLAG_ACTOR_ID, 0);
    if (flag == 0)
        return;

    this->m_flag_id = flag->unique_id;
    flag->m_has_touched_flag = 0;
    this->m_state = daRNk_c::STATE_OFFER_RACE;
    this->m_target_angle_y = vec3_horz_angle(&this->m_pos, &v);
    this->m_step = 0;
}

void daRNk_c::state_show_init_text()
{
    switch (this->m_step) {
        case INIT_TEXT_STEP_TURN:
            if (approach_linear(this->m_prev_angle.y, this->m_target_angle_y, TURN_STEP) != 0) {
                SET_ANIM(this, ANIM_TALK, kAnimLoop);
                this->m_step += 1;
                play_bank3_sound_at(SFX_TURN_TO_TALK, &this->m_cam_space_pos);
                if (this->m_player->create_param == PLAYER_CHAR_MARIO) {
                    sound_play_bank2_2_d(NCS_SE_SYS_SMALL_HAPPY);
                    this->m_is_talking_to_mario = 1;
                }
            }
            this->m_angle.y = this->m_prev_angle.y;
            return;
        case INIT_TEXT_STEP_START_TALK:
            if (this->m_player->get_talk_state() != PLAYER_TALK_STARTING)
                return;
            {
                unsigned int msg;
                FxVec3 v;
                if (this->m_is_talking_to_mario == 0) {
                    msg = MSG_OFFER_NOT_MARIO;
                } else if (g_current_sublevel == ALT_LEVEL_ID) {
                    msg = MSG_OFFER_ALT_LEVEL;
                } else {
                    msg = MSG_OFFER;
                }

                {
                    int z = this->m_pos.z;
                    int y = this->m_pos.y + MSG_ANCHOR_HEIGHT;
                    int x = this->m_pos.x;
                    v.x = x;
                    v.y = y;
                    v.z = z;
                }
                if (this->m_player->show_message(*this, msg, &v, 1, 0) != 0)
                    this->m_step += 1;
            }
            return;
        case INIT_TEXT_STEP_TALK:
            if (this->m_player->get_talk_state() != PLAYER_TALK_HELD)
                return;
            if (this->m_is_talking_to_mario != 0) {
                if (g_msg_choice_result == 1) {
                    this->m_state = daRNk_c::STATE_RACE;
                    this->m_state_timer = 50;
                    SET_ANIM(this, ANIM_IDLE, kAnimLoop);
                    this->m_unused_angle = 0;
                    this->m_is_talking_to_mario = 0;
                } else if (g_msg_choice_result == R_NK_CHOICE_NO) {
                    this->m_state = daRNk_c::STATE_WAIT_FOR_PLAYER;
                    this->m_state_timer = 60;
                    this->m_player->has_finished_talking();
                    SET_ANIM(this, ANIM_IDLE, kAnimLoop);
                    this->m_is_talking_to_mario = 0;
                }
            } else {
                this->m_state = daRNk_c::STATE_WAIT_FOR_PLAYER;
                this->m_state_timer = R_NK_STATE_SHOW_INIT_TEXT_STATE_TIMER_FRAMES;
                this->m_player->has_finished_talking();
                SET_ANIM(this, ANIM_IDLE, kAnimLoop);
            }
            this->m_step = INIT_TEXT_STEP_TURN;
            this->m_horz_speed = 0;
            g_race_timer.reset_timer();
            return;
        default:
            return;
    }
}

void daRNk_c::state_race()
{
    int progress;
    int speed_mul;
    int status;
    int speed_scale;

    switch (this->m_step) {
        case RACE_STEP_RELEASE_PLAYER:
            if (this->m_player->release_from_talk(R_NK_RELEASE_DELAY_FRAMES) != 0)
                this->m_step++;
            return;
        case RACE_STEP_WAIT_TALK_END:
            Audio::play_sub(NCS_BGM_GOAL, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(107), 0);
            if (this->m_player->get_talk_state() != PLAYER_TALK_NONE)
                return;
            Audio::play_sub(NCS_BGM_GOAL, SOUND_VOLUME_MAX, 0, FX32_CONST(127), 0);
            play_bank3_sound_at_position(SFX4_D, &this->m_cam_space_pos);
            Audio::load_and_set_music_layer2(MUSIC_RACE);
            this->m_is_racing = 1;
            this->m_step++;
            SET_ANIM(this, ANIM_RUN_START, kAnimPlayOnce);
            g_show_race_timer = 1;
            g_race_timer.start_timer();
            play_bank3_sound_at(SFX4_D, &this->m_cam_space_pos);
            return;
        case RACE_STEP_RUN:
            progress = follow_path();
            if (this->m_anm_model.file == (BCAFile*)ANIM_RUN)
                play_footsteps();
            if (progress == PATH_DONE) {
                daRFlag_c* flag;
                if (this->m_flag_id == 0)
                    return;
                flag = (daRFlag_c*)dActor_c::find_with_id(this->m_flag_id);
                if (flag == 0)
                    return;
                this->m_state = daRNk_c::STATE_PULL_UP;
                this->m_step = RACE_STEP_RELEASE_PLAYER;
                g_race_timer.stop_timer();
                this->m_player_won = flag->m_has_touched_flag != 0;
                flag->m_has_touched_flag = 1;
                return;
            }
            status = detect_bowling_ball();

            if (this->get_subtraction(
                        this->m_prev_angle.y, CoreLib::atan2(this->m_floor_normal.x, this->m_floor_normal.z)
                )
                >= FX32_CONST(6))
                speed_scale = this->m_floor_normal.y * R_NK_SLOPE_GAIN - FX32_CONST(6);
            else
                speed_scale = FX32_CONST(1.0);
            if (this->m_has_player_used_cannon == 0)
                this->m_has_player_used_cannon = this->m_player->is_being_shot_out_of_cannon();

            speed_mul = R_NK_SPEED_MUL_NORMAL;
            if (this->m_flag_id != 0) {
                daRFlag_c* flag = (daRFlag_c*)dActor_c::find_with_id(this->m_flag_id);
                if (flag != 0) {
                    if (flag->m_has_touched_flag != 0
                        && vec3_dist(&this->m_pos, &this->m_player->m_pos) > CATCH_UP_DIST)
                        speed_mul = R_NK_SPEED_MUL_CATCH_UP;
                    else if (g_current_sublevel == ALT_LEVEL_ID)
                        speed_mul = R_NK_SPEED_MUL_ALT_LEVEL;
                }
            }
            {
                int acc = speed_mul * FX32_CONST(6);
                approach_linear(this->m_horz_speed, FX_MUL(acc, speed_scale), speed_mul * R_NK_ACCEL_UNIT);
            }
            approach_linear(this->m_prev_angle.y, this->m_target_angle_y, TURN_STEP);
            if (this->m_anm_model.file == (BCAFile*)ANIM_RUN) {
                this->m_anm_model.speed = this->m_horz_speed >> 3;
            } else {
                this->m_anm_model.speed = FX32_ONE;
                if (this->m_anm_model.finished() != 0
                    && (this->m_anm_model.file == (BCAFile*)ANIM_RUN_START
                        || this->m_anm_model.file == (BCAFile*)ANIM_LAND))
                    SET_ANIM(this, ANIM_RUN, kAnimLoop);
            }
            if (progress == PATH_NODE_REACHED
                && (this->m_cur_path_pt == this->m_path_pt_to_jump_at1
                    || this->m_cur_path_pt == this->m_path_pt_to_jump_at2)) {
                begin_jump();
                return;
            }
            if (status != 0) {
                if (status < 0)
                    this->m_horz_speed = 0;
                if (status == 0)
                    return;
                begin_jump();
                return;
            }
            if (this->m_with_mesh_clsn.is_on_ground() != 0)
                return;

            SET_ANIM(this, ANIM_JUMP, kAnimPlayOnce);
            this->m_speed.y = FX32_CONST(10);
            this->m_horz_speed = FX_MUL(this->m_horz_speed, FX32_CONST(0.8125));
            this->m_step = RACE_STEP_JUMP;
            return;
        case RACE_STEP_JUMP:
            if (follow_path() == PATH_DONE) {
                daRFlag_c* flag;
                this->m_state = daRNk_c::STATE_PULL_UP;
                this->m_step = RACE_STEP_RELEASE_PLAYER;
                g_race_timer.stop_timer();
                flag = (daRFlag_c*)dActor_c::find_with_id(this->m_flag_id);
                this->m_player_won = flag->m_has_touched_flag != 0;
                flag->m_has_touched_flag = 1;
                SET_ANIM(this, ANIM_LAND, kAnimPlayOnce);
                return;
            }
            approach_linear(this->m_prev_angle.y, this->m_target_angle_y, TURN_STEP);
            if (this->m_with_mesh_clsn.is_on_ground() == 0)
                return;
            this->m_step = RACE_STEP_RUN;
            this->m_vert_accel = -FX32_CONST(2);
            SET_ANIM(this, ANIM_LAND, kAnimPlayOnce);
            this->m_anm_model.curr_frame = 0;
            {
                FxVec3 dust_pos = this->m_pos;
                dust_pos.y += DUST_HEIGHT;
                ParticleFx::EffectSystem::new_simple(PTCL_LANDING_DUST, dust_pos.x, dust_pos.y, dust_pos.z);
            }
            return;
        default:
            return;
    }
}

void daRNk_c::state_decelerate()
{
    approach_linear(this->m_horz_speed, FX32_CONST(3), FX32_ONE);
    if (this->m_anm_model.will_hit_frame((unsigned short)(this->m_anm_model.get_frame_count() - 1)) == 0)
        return;
    this->m_state = daRNk_c::STATE_STOP;
    this->m_horz_speed = FX32_CONST(3);
    this->m_step = 0;
    SET_ANIM(this, ANIM_BRAKE, kAnimPlayOnce);
}

void daRNk_c::state_stop()
{
    approach_linear(this->m_horz_speed, 0, FX32_CONST(4));
    if (!this->m_anm_model.finished())
        return;
    SET_ANIM(this, ANIM_IDLE, kAnimLoop);
    this->m_state = daRNk_c::STATE_POST_RACE_TALK;
    this->m_step = 0;
    this->m_state_timer = 0;
}

void daRNk_c::state_after_race()
{
    FxVec3 player_pos;
    FxVec3 msg_pos;
    FxVec3 star_pos;
    unsigned int msg;
    unsigned short t;
    unsigned short* tp;
    int x;
    int y;
    int z;

    tp = &this->m_state_timer;
    t = *tp;
    if (t != 0) {
        t--;
        *tp = t;
    }

    switch (this->m_step) {
        case AFTER_RACE_STEP_WAIT:
            if (this->m_state_timer != 0)
                return;
            {
                FxVec3* pp = &this->m_player->m_pos;
                player_pos.x = pp->x;
                player_pos.y = pp->y;
                player_pos.z = pp->z;
            }
            if (vec3_dist(&this->m_pos, &player_pos) >= CHAT_DIST)
                return;
            if (this->m_player->start_talk(*this, 1) == 0)
                return;
            this->m_target_angle_y = vec3_horz_angle(&this->m_pos, &player_pos);
            this->m_step++;
            SET_ANIM(this, ANIM_TALK, kAnimLoop);
            if (this->m_has_finished == 0) {
                Audio::stop_loaded_music_layer2();
                sound_play_bank3_2_d(SFX4_D);
                this->m_is_racing = 0;
                this->m_has_finished = 1;
            }
            this->m_restart_talk = 0;
            return;
        case AFTER_RACE_STEP_TURN:
            if (approach_linear(this->m_prev_angle.y, this->m_target_angle_y, TURN_STEP) != 0)
                this->m_step++;
            this->m_angle.y = this->m_prev_angle.y;
            return;
        case AFTER_RACE_STEP_RESULT_MESSAGE:
            if (this->m_player->create_param == PLAYER_CHAR_MARIO) {
                if (this->m_player_won == 0) {
                    msg = MSG_RESULT_KOOPA_FIRST;
                } else if (this->m_has_player_used_cannon != 0) {
                    this->m_player_won = 0;
                    msg = MSG_RESULT_CANNON;
                } else if (g_current_sublevel == ALT_LEVEL_ID) {
                    msg = MSG_RESULT_ALT_LEVEL;
                } else {
                    msg = MSG_RESULT_PLAYER_FIRST;
                }
            } else {
                this->m_player_won = 0;
                this->m_restart_talk = 1;
                msg = MSG_RESULT_NOT_MARIO;
            }
            x = this->m_player->get_talk_state();
            if (x != 0)
                return;
            x = this->m_pos.x;
            z = this->m_pos.z;
            y = this->m_pos.y + MSG_ANCHOR_HEIGHT;
            msg_pos.x = x;
            msg_pos.y = y;
            msg_pos.z = z;
            if (this->m_player->show_message(*this, msg, &msg_pos, 0, 0) != 0)
                this->m_step++;
            return;
        case AFTER_RACE_STEP_WAIT_RESULT_END:
            if (this->m_player->get_talk_state() != PLAYER_TALK_NONE)
                return;
            this->m_step++;
            SET_ANIM(this, ANIM_IDLE, kAnimLoop);
            this->m_state_timer = R_NK_STATE_AFTER_RACE_STATE_TIMER_FRAMES;
            if (this->m_player_won != 0) {
                star_pos.x = this->m_pos.x;
                star_pos.y = this->m_pos.y;
                star_pos.z = this->m_pos.z;
                star_pos.y += STAR_SPAWN_HEIGHT;
                this->untrack_and_spawn_star(
                        this->m_tracked_star, this->mStarID, star_pos, R_NK_STAR_SPAWN_MODE
                );
                return;
            }
            if (this->m_restart_talk == 1) {
                this->m_restart_talk = 0;
                this->m_step = AFTER_RACE_STEP_WAIT;
            }
            return;
        case AFTER_RACE_STEP_IDLE: {
            FxVec3* pp = &this->m_player->m_pos;
            player_pos.x = pp->x;
            player_pos.y = pp->y;
            player_pos.z = pp->z;
        }
            if (vec3_dist(&this->m_pos, &player_pos) >= CHAT_DIST)
                return;
            if (this->m_player->start_talk(*this, 0) != 0)
                this->m_step++;
            return;
        case AFTER_RACE_STEP_WAIT_TALK_START:
            if (this->m_player->get_talk_state() != PLAYER_TALK_STARTING)
                return;
            this->m_target_angle_y = vec3_horz_angle(&this->m_pos, &this->m_player->m_pos);
            SET_ANIM(this, ANIM_TALK, kAnimLoop);
            this->m_step++;
            return;
        case AFTER_RACE_STEP_TURN_TO_PLAYER:
            if (approach_linear(this->m_prev_angle.y, this->m_target_angle_y, TURN_STEP) != 0)
                this->m_step++;
            this->m_angle.y = this->m_prev_angle.y;
            return;
        case AFTER_RACE_STEP_CHAT_MESSAGE: {
            daPly_c* p = this->m_player;
            if (p->create_param == PLAYER_CHAR_MARIO)
                msg = MSG_CHAT_MARIO;
            else
                msg = MSG_CHAT_NOT_MARIO;
            x = p->get_talk_state();
            if (x != 0)
                return;
        }
            x = this->m_pos.x;
            z = this->m_pos.z;
            y = this->m_pos.y + MSG_ANCHOR_HEIGHT;
            msg_pos.x = x;
            msg_pos.y = y;
            msg_pos.z = z;
            if (this->m_player->show_message(*this, msg, &msg_pos, 0, 0) != 0)
                this->m_step++;
            return;
        case AFTER_RACE_STEP_WAIT_CHAT_END:
            if (this->m_player->get_talk_state() != PLAYER_TALK_NONE)
                return;
            this->m_step = AFTER_RACE_STEP_IDLE;
            SET_ANIM(this, ANIM_IDLE, kAnimLoop);
            return;
    }
}

int daRNk_c::follow_path()
{
    daRNk_c* p = this;
    int dxc;
    int dzc;
    int dx;
    int dz;
    int target_x;
    int pos_x;
    int prev_x;
    int target_z;
    int pos_z;
    int prev_z;

    target_x = p->m_path_target.x;
    pos_x = p->m_pos.x;
    prev_x = p->m_prev_path_pt.x;
    dx = target_x - pos_x;
    dxc = target_x - prev_x;
    target_z = p->m_path_target.z;
    pos_z = p->m_pos.z;
    prev_z = p->m_prev_path_pt.z;
    dz = target_z - pos_z;
    dzc = target_z - prev_z;
    p->m_target_angle_y = CoreLib::atan2(dx, dz);
    int dot = (dxc >> 0xc) * (dx >> 0xc) + (dzc >> 0xc) * (dz >> 0xc);
    if (dot <= 0 || vec3_dist(&p->m_pos, &p->m_path_target) < (p->m_horz_speed >> 1)) {
        int v = p->m_path_target.x;
        p->m_prev_path_pt.x = v;
        p->m_prev_path_pt.y = p->m_path_target.y;
        p->m_prev_path_pt.z = p->m_path_target.z;
        p->m_cur_path_pt++;
        if (p->m_cur_path_pt >= p->m_num_path_pts) {
            p->m_cur_path_pt = 0;
        }
        int idx = p->m_cur_path_pt;
        if (idx == 0)
            return PATH_DONE;
        p->m_path_ptr.get_node(p->m_path_target, idx);
        return PATH_NODE_REACHED;
    }
    return PATH_TRAVELLING;
}

int daRNk_c::detect_bowling_ball()
{
    daIbl_c* other;
    s16 angle;
    s32 dist;
    s16 self_angle;
    s16 other_angle;
    u16 idx;
    s16 table_val;
    s32 other_k;
    s32 fixed1;
    s32 r;

    other = (daIbl_c*)this->closest_with_actor_id(IRON_BALL_ACTOR_ID);
    if (other != 0 && other->m_variant == da_ibl_kind_path_slope) {
        angle = vec3_horz_angle(&this->m_pos, &other->m_pos);
        dist = vec3_dist(&this->m_pos, &other->m_pos);
        self_angle = this->m_prev_angle.y;
        other_angle = other->m_prev_angle.y;
        idx = (s16)(other_angle - self_angle);
        table_val = FX_CosIdx(idx >> 4);
        other_k = other->m_horz_speed;
        fixed1 = FX_MUL(other_k, table_val);

        r = this->get_subtraction(self_angle, angle);
        if (r < DEG(90)) {
            if (dist < BALL_AHEAD_RANGE) {
                if (fixed1 < FX_MUL(this->m_horz_speed, R_NK_BALL_SPEED_MARGIN))
                    return BALL_AHEAD_JUMP;
                this->m_horz_speed -= FX32_CONST(2);
            }
        } else if (dist < BALL_BEHIND_RANGE && fixed1 > this->m_horz_speed) {
            return BALL_BEHIND_STOP_AND_JUMP;
        }
    }
    return BALL_NONE;
}

void daRNk_c::begin_jump()
{
    SET_ANIM(this, ANIM_JUMP, kAnimPlayOnce);
    this->m_speed.y = FX32_CONST(45);
    this->m_vert_accel = -FX32_CONST(4);
    this->m_step = RACE_STEP_JUMP;
}

void daRNk_c::play_footsteps()
{
    unsigned int kind = ((unsigned int)(this->m_anm_model.curr_frame << 4)) >> 16;

    if ((kind >= R_NK_FOOT_A_FIRST && kind <= R_NK_FOOT_A_LAST)
        || (kind >= R_NK_FOOT_B_FIRST && kind <= R_NK_FOOT_B_LAST)) {
        if (this->m_footstep_done != 0)
            return;
        play_bank3_sound_at(SFX_FOOTSTEP, &this->m_cam_space_pos);
        this->m_footstep_done = 1;
        s16 ang = this->m_angle.y + 0x4000;
        FxVec3 pos = this->m_pos;
        pos.y += FX32_CONST(30);
        if (kind <= R_NK_FOOT_A_LAST) {
            pos.x -= FX_SinIdx((u16)ang >> 4) * R_NK_FOOTSTEP_SIDE_OFFSET;
            pos.z -= FX_CosIdx((u16)ang >> 4) * R_NK_FOOTSTEP_SIDE_OFFSET;
        } else {
            pos.x += FX_SinIdx((u16)ang >> 4) * R_NK_FOOTSTEP_SIDE_OFFSET;
            pos.z += FX_CosIdx((u16)ang >> 4) * R_NK_FOOTSTEP_SIDE_OFFSET;
        }
        ParticleFx::EffectSystem::new_simple(PTCL_FOOTSTEP_DUST, pos.x, pos.y, pos.z);
    } else {
        this->m_footstep_done = 0;
    }
}

state_func s_r_nk_states[6] = {
    &daRNk_c::state_wait_before_race, &daRNk_c::state_show_init_text, &daRNk_c::state_race,
    &daRNk_c::state_decelerate,       &daRNk_c::state_stop,           &daRNk_c::state_after_race,
};
ModelFileRef gda_r_nk_nokonoko_model_file(ASSET_NOKONOKO_BMD);
AnimationFileRef g_r_nk_nokonoko_walk_st_animation_file(ASSET_NOKONOKO_WALK_ST_BCA);
AnimationFileRef g_r_nk_nokonoko_walk_animation_file(ASSET_NOKONOKO_WALK_BCA);
AnimationFileRef gda_r_nk_nokonoko_walk_ed_animation_file(ASSET_NOKONOKO_WALK_ED_BCA);
AnimationFileRef gda_r_nk_nokonoko_wait1_animation_file(ASSET_NOKONOKO_WAIT1_BCA);
AnimationFileRef gda_r_nk_nokonoko_wait2_animation_file(ASSET_NOKONOKO_WAIT2_BCA);
AnimationFileRef g_nokonoko_jump_st_animation_file(ASSET_NOKONOKO_JUMP_ST_BCA);
AnimationFileRef g_nokonoko_jump_ed_animation_file(ASSET_NOKONOKO_JUMP_ED_BCA);
