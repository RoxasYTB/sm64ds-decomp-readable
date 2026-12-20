#include "game/actors/npc/racing_penguin.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/surface_attributes.h"
#include "engine/collision/surface_hit.h"
#include "audio/sound_player.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/approach.h"
#include "game/actor/spawn_params.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"
#include "game/player/player_dialog_ids.h"

#define PG_RCER_TOTAL_STARS 150
#define PG_RCER_STAR_MARKER_TYPE 2
#define PG_RCER_MODEL_SCALE 0x1999
#define PG_RCER_STAR_ID_SHIFT 8
#define PG_RCER_STAR_ID_MASK 0xf
#define PG_RCER_TURN_RATE 0x514
#define PG_RCER_SHOW_MESSAGE_LAST 2
#define PG_RCER_CHOICE_NO 2
#define PG_RCER_RELEASE_DELAY_FRAMES 90
#define PG_RCER_PATH_TURN_DIVISOR 2
#define PG_RCER_NODES_BEFORE_END 2
#define PG_RCER_FOOT_FRAME_A 9
#define PG_RCER_FOOT_FRAME_B 0x15
#define PG_RCER_MSG_CHEATED 0xa9
#define PG_RCER_MSG_PENGUIN_WON 0xaa
#define PG_RCER_MSG_PLAYER_WON 0xa8
#define PG_RCER_STAR_SPAWN_MODE 4
#define PG_RCER_SPEED_PER_NODE 0x54cc
#define PG_RCER_BASE_SPEED FX32_CONST(74.5)
#define PG_RCER_PARAM_PATH_ID_MASK 0xff

#define PG_RCER_MSG_STATE_SHOW_INIT_TEXT 0xab
#define PG_RCER_MSG_STATE_SHOW_INIT_TEXT_2 0xa7

#define PG_RCER_NUM_ANIM_FILES 7
#define PG_RCER_NUM_MODEL_FILES 3

#define PG_RCER_STATE_SHOW_INIT_TEXT_TALK_WAIT_TIMER_FRAMES 90

#define PG_RCER_SHADOW_ALPHA 15

#define INIT_TEXT_STEP_TURN_TO_PLAYER 0
#define INIT_TEXT_STEP_WAIT_ANSWER 1

#define PREPARE_STEP_RELEASE_TALK 0
#define PREPARE_STEP_TURN_TO_START 1
#define PREPARE_STEP_WAIT_ANIM 2

#define RACE_STEP_START_SLIDE 0
#define RACE_STEP_SLIDE 1
#define RACE_STEP_STAND_UP 2

#define FINISH_STEP_WALK_TO_END 0
#define FINISH_STEP_TURN_TO_PLAYER 1

#define FINAL_TEXT_STEP_WAIT_PLAYER_NEAR 0
#define FINAL_TEXT_STEP_TURN_TO_PLAYER 1
#define FINAL_TEXT_STEP_WAIT_ANSWER 2

#define STATE_WAIT_FOR_MARIO 0
#define STATE_SHOW_INIT_TEXT 1
#define STATE_PREPARE_FOR_RACE 2
#define STATE_RACE 3
#define STATE_FINISH_RACE 4
#define STATE_SHOW_FINAL_TEXT 5

extern "C" {
extern unsigned char g_msg_choice_result;
}
extern unsigned char count_stars(void);

enum RacingPenguinAsset {
    ASSET_PENGUIN_BMD = 0x03fb,
    ASSET_PENGUIN_ANGRY_BTP = 0x03fd,
    ASSET_PENGUIN_DIVE_BCA = 0x0400,
    ASSET_PENGUIN_JUMP_ED_BCA = 0x0401,
    ASSET_PENGUIN_JUMP_ST_BCA = 0x0402,
    ASSET_PENGUIN_SLIDER_BCA = 0x0403,
    ASSET_PENGUIN_SLIDER_BTP = 0x0404,
    ASSET_PENGUIN_STAND_UP_BCA = 0x0405,
    ASSET_PENGUIN_WAIT1_BCA = 0x0406,
    ASSET_PENGUIN_WAIT1_BTP = 0x0407,
    ASSET_PENGUIN_WALK_BCA = 0x0408
};

ModelFileRef g_ov019_penguin_model_file(ASSET_PENGUIN_BMD);
AnimationFileRef g_ov019_penguin_wait1_animation_file(ASSET_PENGUIN_WAIT1_BCA);
AnimationFileRef g_ov019_penguin_walk_animation_file(ASSET_PENGUIN_WALK_BCA);
AnimationFileRef g_penguin_jump_st_animation_file(ASSET_PENGUIN_JUMP_ST_BCA);
AnimationFileRef g_penguin_jump_ed_animation_file(ASSET_PENGUIN_JUMP_ED_BCA);
AnimationFileRef g_penguin_dive_animation_file(ASSET_PENGUIN_DIVE_BCA);
AnimationFileRef g_penguin_slider_animation_file(ASSET_PENGUIN_SLIDER_BCA);
AnimationFileRef g_penguin_stand_up_animation_file(ASSET_PENGUIN_STAND_UP_BCA);
TexPatternFileRef g_ov019_penguin_angry_texture_sequence_file(ASSET_PENGUIN_ANGRY_BTP);
TexPatternFileRef g_penguin_slider_texture_sequence_file(ASSET_PENGUIN_SLIDER_BTP);
TexPatternFileRef g_ov019_penguin_wait1_texture_sequence_file(ASSET_PENGUIN_WAIT1_BTP);

extern SharedFileRef* const s_pg_rcer_model_files[3] = {
    &g_ov019_penguin_angry_texture_sequence_file,
    &g_penguin_slider_texture_sequence_file,
    &g_ov019_penguin_wait1_texture_sequence_file,
};

extern SharedFileRef* const s_pg_rcer_anim_files[7] = {
    &g_ov019_penguin_wait1_animation_file, &g_ov019_penguin_walk_animation_file,
    &g_penguin_jump_st_animation_file,     &g_penguin_jump_ed_animation_file,
    &g_penguin_dive_animation_file,        &g_penguin_slider_animation_file,
    &g_penguin_stand_up_animation_file,
};

DaPgRcerState s_pg_rcer_states[6]
        = { { &daPgRcer_c::init_state_wait_for_mario, &daPgRcer_c::state_wait_for_mario },
            { &daPgRcer_c::init_state_show_init_text, &daPgRcer_c::state_show_init_text },
            { &daPgRcer_c::init_state_prepare_for_race, &daPgRcer_c::state_prepare_for_race },
            { &daPgRcer_c::init_state_race, &daPgRcer_c::state_race },
            { &daPgRcer_c::init_state_finish_race, &daPgRcer_c::state_finish_race },
            { &daPgRcer_c::init_state_show_final_text, &daPgRcer_c::state_show_final_text } };

FxVec3 s_race_goal_pos(-0x18c28a1, -0x164c644, -0x18f1a11);
FxVec3 s_race_talk_pos(-0x1290000, 0x600000, 0);

daPgRcer_c* da_pg_rcer_c_class_init()
{
    return new daPgRcer_c();
}

SpawnInfo<daPgRcer_c> g_profile_penguin_racer
        = { da_pg_rcer_c_class_init, 0x0103, 0x0075, 2, 0x96000, 0x96000, 0x02648000, 0x02648000 };

int daPgRcer_c::init_resources()
{
    int i;

    m_anm_model.set_file(dExtSimpleModel_c::load_file(g_ov019_penguin_model_file), 1, 1);

    for (i = 0; i < PG_RCER_NUM_ANIM_FILES; i++)
        dExtFrameCtrl_c::load_file(*s_pg_rcer_anim_files[i]);

    for (int j = 0; j < PG_RCER_NUM_MODEL_FILES; j++) {
        SharedFileRef* t = s_pg_rcer_model_files[j];
        dExtAnmTexPat_c::load_file(*t);
        dExtAnmTexPat_c::prepare(*(BMDFile*)g_ov019_penguin_model_file.file_ptr, *(BTPFile*)t->file_ptr);
    }

    if (m_shadow_model.init_cylinder() == 0)
        return 0;

    if (count_stars() == PG_RCER_TOTAL_STARS) {
        md_cc_ac_c.init(this, FX32_CONST(208), FX32_CONST(300), DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT, 0);
        m_scale.x = PG_RCER_MODEL_SCALE;
        m_scale.y = FX32_ONE;
        m_scale.z = PG_RCER_MODEL_SCALE;
        m_with_mesh_clsn.init(this, FX32_CONST(208), FX32_CONST(208), 0, 0);
        set_ranges(FX32_CONST(240), FX32_CONST(240), FX32_CONST(7200), FX32_CONST(7200));
    } else {
        md_cc_ac_c.init(this, FX32_CONST(130), FX32_CONST(300), DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT, 0);
        m_scale.x = FX32_ONE;
        m_scale.y = FX32_ONE;
        m_scale.z = FX32_ONE;
        m_with_mesh_clsn.init(this, FX32_CONST(130), FX32_CONST(130), 0, 0);
    }

    m_star_slot = track_star(
            (u8)((create_param >> PG_RCER_STAR_ID_SHIFT) & PG_RCER_STAR_ID_MASK), PG_RCER_STAR_MARKER_TYPE
    );
    set_state(STATE_WAIT_FOR_MARIO);
    m_path.from_id(create_param & PG_RCER_PARAM_PATH_ID_MASK);
    m_path_node_index = 0;
    m_path.get_node(m_pos, m_path_node_index);
    advance_path_node();
    update_model_matrix();
    return 1;
}

int daPgRcer_c::behavior()
{
    call_state_behavior();
    m_anm_model.dExtFrameCtrl_c::advance();
    m_texture_sequence.advance();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    update_model_matrix();
    return 1;
}

int daPgRcer_c::render()
{
    m_texture_sequence.refresh_frame(m_anm_model.data);
    m_anm_model.render(&m_scale);
    return 1;
}

void daPgRcer_c::on_pending_destroy()
{ }

int daPgRcer_c::cleanup_resources()
{
    g_ov019_penguin_model_file.release();
    for (int i = 0; i < PG_RCER_NUM_ANIM_FILES; i++)
        s_pg_rcer_anim_files[i]->release();
    for (int i = 0; i < PG_RCER_NUM_MODEL_FILES; i++)
        s_pg_rcer_model_files[i]->release();
    return 1;
}

void daPgRcer_c::set_state(int state)
{
    m_state_desc = &s_pg_rcer_states[state];
    call_state_init();
}

void daPgRcer_c::call_state_init()
{
    da_pg_rcer_state_method* p = &m_state_desc->m_init_slot;
    (this->**p)();
}

void daPgRcer_c::call_state_behavior()
{
    da_pg_rcer_state_method* p = &m_state_desc->m_behavior_slot;
    (this->**p)();
}

int daPgRcer_c::init_state_wait_for_mario()
{
    m_vert_accel = 0;
    m_terminal_velocity = 0;
    m_anm_model.set_anim((BCAFile*)g_ov019_penguin_wait1_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.speed = FX32_ONE;
    m_texture_sequence.set_file(
            *(BTPFile*)g_ov019_penguin_wait1_texture_sequence_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
    );
    m_action = STATE_WAIT_FOR_MARIO;
    return 1;
}

int daPgRcer_c::state_wait_for_mario()
{
    if (dec_if_above0_byte(&m_talk_wait_timer))
        return 1;
    daPly_c* pl = closest_player();
    if (pl == 0)
        return 1;
    int radius = md_cc_ac_c.radius;
    if (vec3_dist(&m_pos, &pl->m_pos) < radius + FX32_CONST(120)) {
        if (pl->start_talk(*this, 1)) {
            m_talk_player = pl;
            set_state(STATE_SHOW_INIT_TEXT);
        }
    }
    return 1;
}

int daPgRcer_c::init_state_show_init_text()
{
    m_action_step = INIT_TEXT_STEP_TURN_TO_PLAYER;
    play_bank3_sound_at(NCS_SE_SCT_LPN_VOICE, &m_cam_space_pos);
    m_action = STATE_SHOW_INIT_TEXT;
    return 1;
}

int daPgRcer_c::state_show_init_text()
{
    switch (m_action_step) {
        case INIT_TEXT_STEP_TURN_TO_PLAYER: {
            short ang = vec3_horz_angle(&m_pos, &m_talk_player->m_pos);
            if (approach_linear(m_angle.y, ang, PG_RCER_TURN_RATE) != 0) {
                FxVec3 pos;
                int msg;
                int eq;
                int y;
                int z;
                pos.x = m_pos.x;
                y = m_pos.y;
                pos.y = y;
                z = m_pos.z;
                pos.z = z;
                pos.y = y + FX32_CONST(400);
                eq = (count_stars() == PG_RCER_TOTAL_STARS);
                if (eq != 0)
                    msg = PG_RCER_MSG_STATE_SHOW_INIT_TEXT;
                else
                    msg = PG_RCER_MSG_STATE_SHOW_INIT_TEXT_2;
                if (m_talk_player->show_message(*this, (short)msg, &pos, 1, PG_RCER_SHOW_MESSAGE_LAST) != 0) {
                    ++m_action_step;
                }
            }
            break;
        }
        case INIT_TEXT_STEP_WAIT_ANSWER:
            if (m_talk_player->get_talk_state() == PLAYER_TALK_HELD) {
                unsigned char choice = g_msg_choice_result;
                if (choice == 1) {
                    sound_play_bank2_2_d(NCS_SE_SYS_MENU_DECIDE);
                    set_state(STATE_PREPARE_FOR_RACE);
                } else if (choice == PG_RCER_CHOICE_NO) {
                    sound_play_bank2_2_d(NCS_SE_SYS_TITLE_RETBUTTON);
                    m_talk_wait_timer = PG_RCER_STATE_SHOW_INIT_TEXT_TALK_WAIT_TIMER_FRAMES;
                    m_talk_player->has_finished_talking();
                    set_state(STATE_WAIT_FOR_MARIO);
                }
            }
            break;
    }
    return 1;
}

int daPgRcer_c::init_state_prepare_for_race()
{
    m_anm_model.set_anim((BCAFile*)g_penguin_jump_st_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    m_speed.y = FX32_CONST(22);
    m_action_step = PREPARE_STEP_RELEASE_TALK;
    Audio::play_sub(NCS_BGM_GOAL, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(21.4), 0);
    play_bank3_sound_at(NCS_SE_SCT_SPN_JUMP, &m_cam_space_pos);
    m_action = STATE_PREPARE_FOR_RACE;
    return 1;
}

int daPgRcer_c::state_prepare_for_race()
{
    switch (m_action_step) {
        case PREPARE_STEP_RELEASE_TALK:
            if (m_talk_player->release_from_talk(PG_RCER_RELEASE_DELAY_FRAMES) != 0) {
                ++m_action_step;
            }
            break;
        case PREPARE_STEP_TURN_TO_START:
            update_angle(m_prev_angle.y, m_target_ang_y, PG_RCER_PATH_TURN_DIVISOR, DEG(11.25));
            m_angle.y = m_prev_angle.y;
            update_pos(&md_cc_ac_c);
            update_floor_and_walls(&m_with_mesh_clsn);
            if (m_with_mesh_clsn.just_hit_ground() != 0) {
                m_anm_model.set_anim(
                        (BCAFile*)g_penguin_jump_ed_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
                );
                ++m_action_step;
            }
            break;
        case PREPARE_STEP_WAIT_ANIM:
            if (m_anm_model.dExtFrameCtrl_c::finished() != 0) {
                m_anm_model.set_anim(
                        (BCAFile*)g_ov019_penguin_wait1_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
                );
            }
            if (m_talk_player->get_talk_state() == PLAYER_TALK_NONE) {
                Audio::play_sub(NCS_BGM_GOAL, SOUND_VOLUME_MAX, 0, FX32_CONST(21.4), 0);
                play_bank3_sound_at(NCS_SE_SCT_READY_GO_SHOT, &m_cam_space_pos);
                set_state(STATE_RACE);
            }
            break;
    }
    return 1;
}

int daPgRcer_c::init_state_race()
{
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    m_anm_model.set_anim((BCAFile*)g_penguin_dive_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    m_texture_sequence.set_file(
            *(BTPFile*)g_penguin_slider_texture_sequence_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
    );
    m_horz_speed = FX32_CONST(48);
    m_action_step = RACE_STEP_START_SLIDE;
    m_player_finished = 0;
    m_action = STATE_RACE;
    return 1;
}

int daPgRcer_c::state_race()
{
    switch (m_action_step) {
        case RACE_STEP_START_SLIDE:
            if (follow_path()) {
                advance_path_node();
            }
            if (m_anm_model.dExtFrameCtrl_c::finished()) {
                m_anm_model.set_anim(
                        (BCAFile*)g_penguin_slider_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
                );
                m_anm_model.speed = FX32_ONE;
                m_action_step++;
            }
            update_pos(&md_cc_ac_c);
            update_floor_and_walls(&m_with_mesh_clsn);
            if (m_player_cheated == 0 && m_player_finished == 0) {
                {
                    FxVec3 v;
                    v.x = m_pos.x;
                    v.y = m_pos.y;
                    v.z = m_pos.z;
                    if (is_near_path_node(&v, m_penguin_checkpoints)) {
                        m_penguin_checkpoints++;
                    }
                }
                {
                    daPly_c* o = m_talk_player;
                    const FxVec3* p = &o->m_pos;
                    FxVec3 v;
                    v.x = p->x;
                    v.y = p->y;
                    v.z = p->z;
                    if (is_near_path_node(&v, m_player_checkpoints)) {
                        m_player_checkpoints++;
                    }
                }
            }
            break;

        case RACE_STEP_SLIDE:
            if (follow_path()) {
                if (m_path_node_index >= (int)m_path.count_points() - PG_RCER_NODES_BEFORE_END) {
                    m_anm_model.set_anim(
                            (BCAFile*)g_penguin_stand_up_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
                    );
                    m_action_step++;
                } else {
                    advance_path_node();
                }
            }
            update_pos(&md_cc_ac_c);
            update_floor_and_walls(&m_with_mesh_clsn);
            if (m_player_cheated == 0 && m_player_finished == 0
                && m_path_node_index < (int)m_path.count_points() - PG_RCER_NODES_BEFORE_END) {
                {
                    FxVec3 v;
                    v.x = m_pos.x;
                    v.y = m_pos.y;
                    v.z = m_pos.z;
                    if (is_near_path_node(&v, m_penguin_checkpoints)) {
                        m_penguin_checkpoints++;
                    }
                }
                {
                    daPly_c* o = m_talk_player;
                    const FxVec3* p = &o->m_pos;
                    FxVec3 v;
                    v.x = p->x;
                    v.y = p->y;
                    v.z = p->z;
                    if (is_near_path_node(&v, m_player_checkpoints)) {
                        m_player_checkpoints++;
                    }
                }
            }
            if (m_player_checkpoints > 1) {
                int val = get_target_speed(m_player_checkpoints - m_penguin_checkpoints);
                if (m_player_cheated != 0 || m_player_finished != 0) {
                    val = FX32_CONST(101);
                }
                approach_linear(m_horz_speed, val, FX32_CONST(0.5));
            }
            if (m_penguin_finished == 0 && vec3_dist(&s_race_goal_pos, &m_pos) < FX32_CONST(400)) {
                if (m_player_finished != 0) {
                    m_penguin_won = 0;
                } else {
                    m_penguin_won = 1;
                }
                m_penguin_finished = 1;
            }
            m_slide_sound = Audio::play_long(
                    m_slide_sound, NCS_SEQARC_SCENE, NCS_SE_SCL_LPN_SLIDE, m_cam_space_pos, 0
            );
            m_dust_particle = ParticleFx::EffectSystem::New(
                    m_dust_particle, PTCL_SLIDE_DUST, m_pos.x, m_pos.y + FX32_CONST(50), m_pos.z, 0, 0
            );
            break;

        case RACE_STEP_STAND_UP:
            if (m_anm_model.dExtFrameCtrl_c::finished()) {
                set_state(STATE_FINISH_RACE);
            }
            break;
    }

    check_fall_cheat();
    if (vec3_dist(&s_race_talk_pos, &m_talk_player->m_pos) < FX32_CONST(640)) {
        m_player_cheated = 1;
    }
    if (vec3_dist(&s_race_goal_pos, &m_talk_player->m_pos) < FX32_CONST(400)) {
        m_player_finished = 1;
    }
    return 1;
}

int daPgRcer_c::init_state_finish_race()
{
    m_anm_model.set_anim((BCAFile*)g_ov019_penguin_walk_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.speed = FX32_ONE;
    m_texture_sequence.set_file(
            *(BTPFile*)g_ov019_penguin_wait1_texture_sequence_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
    );
    m_action_step = FINISH_STEP_WALK_TO_END;
    m_horz_speed = FX32_CONST(5);
    m_action = STATE_FINISH_RACE;
    return 1;
}

int daPgRcer_c::state_finish_race()
{
    FxVec3 node;
    switch (m_action_step) {
        case FINISH_STEP_WALK_TO_END: {
            int n = m_path.count_points();
            m_path.get_node(node, n - 1);
            m_path_dist = vec3_dist(&m_pos, &node);
            m_target_ang_y = vec3_horz_angle(&m_pos, &node);
            approach_linear(m_angle.y, m_target_ang_y, DEG(2.8125));
            m_prev_angle.y = m_angle.y;
            if (m_path_dist < m_horz_speed) {
                m_horz_speed = m_path_dist;
                ++m_action_step;
            }
            update_pos(&md_cc_ac_c);
            update_floor_and_walls(&m_with_mesh_clsn);
            {
                unsigned int frame = ((unsigned int)m_anm_model.curr_frame << 4) >> 0x10;
                if (frame == PG_RCER_FOOT_FRAME_A || frame == PG_RCER_FOOT_FRAME_B) {
                    play_bank3_sound_at(NCS_SE_SCT_LPN_WALK, &m_cam_space_pos);
                }
            }
            break;
        }
        case FINISH_STEP_TURN_TO_PLAYER: {
            short ang = vec3_horz_angle(&m_pos, &m_talk_player->m_pos);
            if (approach_linear(m_angle.y, ang, PG_RCER_TURN_RATE) != 0) {
                set_state(STATE_SHOW_FINAL_TEXT);
            }
            break;
        }
    }
    {
        unsigned int frame = ((unsigned int)m_anm_model.curr_frame << 4) >> 0x10;
        if (frame == PG_RCER_FOOT_FRAME_A || frame == PG_RCER_FOOT_FRAME_B) {
            play_bank3_sound_at(NCS_SE_SCT_SPN_WALK, &m_cam_space_pos);
        }
    }
    return 1;
}

int daPgRcer_c::init_state_show_final_text()
{
    m_anm_model.set_anim((BCAFile*)g_ov019_penguin_wait1_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.speed = FX32_ONE;
    m_action_step = FINAL_TEXT_STEP_WAIT_PLAYER_NEAR;
    m_action = STATE_SHOW_FINAL_TEXT;
    return 1;
}

int daPgRcer_c::state_show_final_text()
{
    switch (m_action_step) {
        case FINAL_TEXT_STEP_WAIT_PLAYER_NEAR: {
            int radius = md_cc_ac_c.radius;
            int d = vec3_dist(&m_pos, &m_talk_player->m_pos);
            if (d < radius + FX32_CONST(120)) {
                if (m_talk_player->start_talk(*this, 1) != 0) {
                    ++m_action_step;
                }
            }
            break;
        }
        case FINAL_TEXT_STEP_TURN_TO_PLAYER: {
            short ang = vec3_horz_angle(&m_pos, &m_talk_player->m_pos);
            if (approach_linear(m_angle.y, ang, PG_RCER_TURN_RATE) != 0) {
                unsigned int id;
                FxVec3 v;
                int z = m_pos.z;
                int y = m_pos.y + FX32_CONST(400);
                int x = m_pos.x;
                v.x = x;
                v.y = y;
                v.z = z;
                if (m_player_cheated != 0) {
                    id = PG_RCER_MSG_CHEATED;
                    m_texture_sequence.set_file(
                            *(BTPFile*)g_ov019_penguin_angry_texture_sequence_file.file_ptr,
                            ANIM_LOOP,
                            FX32_ONE,
                            0
                    );
                    m_penguin_won = 1;
                } else {
                    if (m_penguin_won != 0)
                        id = PG_RCER_MSG_PENGUIN_WON;
                    else
                        id = PG_RCER_MSG_PLAYER_WON;
                }
                if (m_talk_player->show_message(*this, id, &v, 1, PG_RCER_SHOW_MESSAGE_LAST) != 0) {
                    play_bank3_sound_at(NCS_SE_SCT_LPN_VOICE, &m_cam_space_pos);
                    ++m_action_step;
                }
            }
            break;
        }
        case FINAL_TEXT_STEP_WAIT_ANSWER:
            if (m_talk_player->get_talk_state() == PLAYER_TALK_HELD) {
                if (m_penguin_won == 0) {
                    untrack_and_spawn_star(
                            m_star_slot,
                            (unsigned char)((create_param >> PG_RCER_STAR_ID_SHIFT) & PG_RCER_STAR_ID_MASK),
                            m_pos,
                            PG_RCER_STAR_SPAWN_MODE
                    );
                }
                m_talk_player->has_finished_talking();
                m_texture_sequence.set_file(
                        *(BTPFile*)g_ov019_penguin_wait1_texture_sequence_file.file_ptr,
                        ANIM_LOOP,
                        FX32_ONE,
                        0
                );
                ++m_action_step;
            }
            break;
    }
    return 1;
}

void daPgRcer_c::update_model_matrix()
{
    matrix4_x3_from_rotation_y(&m_anm_model.mat4x3, m_angle.y);
    m_anm_model.mat4x3.t.x = m_pos.x >> 3;
    m_anm_model.mat4x3.t.y = m_pos.y >> 3;
    m_anm_model.mat4x3.t.z = m_pos.z >> 3;
    drop_shadow_rad_height(
            m_shadow_model, m_anm_model.mat4x3, FX32_CONST(320), FX32_CONST(80), PG_RCER_SHADOW_ALPHA
    );
}

void daPgRcer_c::update_floor_and_walls(dBgCh_Actr* clsn)
{
    FxVec3 floor_normal;
    FxVec3 wall_normal;
    clsn->update_discrete_no_lava2_veneer();
    if (clsn->is_on_ground()) {
        clsn->get_floor_result()->surface.copy_normal_to(floor_normal);
        if (floor_normal.y != 0) {
            int x = FX_MUL(floor_normal.x, m_speed.x);
            int y = FX_MUL(floor_normal.z, m_speed.z);
            m_speed.y = -(FX_Div(x + y, floor_normal.y) + FX32_CONST(8));
            if (m_speed.y > 0)
                m_speed.y = 0;
        }
    }
    if (clsn->is_on_wall()) {
        clsn->get_wall_result()->surface.copy_normal_to(wall_normal);
    }
}

void daPgRcer_c::advance_path_node()
{
    FxVec3 node;
    m_path_node_index = m_path_node_index + 1;
    m_path.get_node(node, m_path_node_index);
    m_path_dist = vec3_dist(&m_pos, &node);
    m_target_ang_y = vec3_horz_angle(&m_pos, &node);
}

int daPgRcer_c::follow_path()
{
    update_angle(m_prev_angle.y, m_target_ang_y, PG_RCER_PATH_TURN_DIVISOR, DEG(8.4375));
    int n = m_path_node_index;
    if (n >= (int)m_path.count_points() - PG_RCER_NODES_BEFORE_END) {
        m_angle.y = m_prev_angle.y;
    } else {
        FxVec3 node;
        m_path.get_node(node, n + 1);
        m_angle.y = vec3_horz_angle(&m_pos, &node);
    }
    m_path_dist = m_path_dist - m_horz_speed;
    return m_path_dist < 0;
}

void daPgRcer_c::check_fall_cheat()
{
    if (m_player_cheated != 0)
        return;
    daPly_c* t = m_talk_player;
    if (t->m_is_airborne != 0) {
        int vert_speed = t->m_speed.y;
        int terminal_vel = t->m_terminal_velocity;
        if (vert_speed > terminal_vel)
            return;
        {
            int d = vert_speed;
            if (d < 0)
                d = -d;
            m_fall_accum = m_fall_accum + d;
            if (m_fall_accum > FX32_CONST(2000))
                m_player_cheated = 1;
        }
        return;
    }
    m_fall_accum = 0;
}

int daPgRcer_c::is_near_path_node(FxVec3* pos, unsigned int node_index)
{
    FxVec3 node;
    m_path.get_node(node, node_index);
    fx32 dist = vec3_horz_dist(&node, pos);
    return dist <= FX32_CONST(800);
}

int daPgRcer_c::get_target_speed(int player_lead)
{
    int speed = player_lead * PG_RCER_SPEED_PER_NODE + PG_RCER_BASE_SPEED;

    if (speed > FX32_CONST(101)) {
        speed = FX32_CONST(101);
    }
    if (speed < FX32_CONST(48)) {
        speed = FX32_CONST(48);
    }

    return speed;
}
