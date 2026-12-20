#include "game/actors/item/rabbit_key.h"
#include "game/actor/spawn_params.h"
#include "game/game_common.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "game/camera/camera.h"
#include "menu/message/message_screen.h"
#include "audio/sound_player.h"
#include "engine/math/approach.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/save/save_section.h"
#include "audio/sound_ids.h"

#define OBJ_MIP_KEY_STATE_LOOSE_ENTER_STATE_TIMER_FRAMES 10

#define OBJ_MIP_KEY_KEY_KIND_PARAM_MASK 0xff

#define OBJ_MIP_KEY_MSG_STATE_CARRIED 0x18b

#define OBJ_MIP_KEY_VOLUME_DUCKED_JINGLE 18

#define OBJ_MIP_KEY_POS_SHIFT 3

#define OBJ_MIP_KEY_SHADOW_ALPHA 15

#define TALK_STEP_START_JINGLE 0
#define TALK_STEP_WAIT_CHOICE 1
#define TALK_STEP_WAIT_SAVED 2
#define TALK_STEP_WAIT_SAVED_THEN_MINIGAME 3
#define TALK_STEP_MESSAGE 4
#define TALK_STEP_JINGLE_AND_CHOICE 6
#define TALK_STEP_WAIT_TALK_END 10

#define OBJ_MIP_KEY_MUSIC_FADE_RESTORE 0x7444
#define OBJ_MIP_KEY_MUSIC_FADE_DUCK 0x15ccc
#define OBJ_MIP_KEY_CHOICE3_SAVE_MINIGAME 2
#define OBJ_MIP_KEY_CHOICE3_CONTINUE 3
#define OBJ_MIP_KEY_CHOICE2_CONTINUE 2
#define OBJ_MIP_KEY_KIND_SPECIAL 0x4d
#define OBJ_MIP_KEY_KIND_RABBIT_7 7
#define OBJ_MIP_KEY_FLAGS1_SPECIAL_TAKEN 0x80
#define OBJ_MIP_KEY_MSG_MINIGAME_KEY 0x189
#define OBJ_MIP_KEY_MSG_RABBIT_7_KEY 0x18c
#define OBJ_MIP_KEY_MSG_SPECIAL_KEY 0x149
#define OBJ_MIP_KEY_CARRIED_SPIN 0x500
void collect_minigame_key(int rabbit, int character);
void start_minigame_menu(u8 return_to_rec_room);

extern dCamera_c* g_camera;
extern u8 g_msg_box_open;
extern u8 g_msg_choice_result;

extern ModelFileRef g_mip_key_model_file;
extern RabbitKeyState s_mip_key_loose_state;
extern RabbitKeyState s_mip_key_carried_state;

extern mip_key_pmf s_state_loose_enter_pmf;
extern mip_key_pmf s_state_loose_pmf;
extern mip_key_pmf s_state_carried_enter_pmf;
extern mip_key_pmf s_state_carried_pmf;

#pragma defer_codegen off

daObj_Mip_Key_c::~daObj_Mip_Key_c()
{ }

void daObj_Mip_Key_c::finish_conversation()
{
    Audio::play_sub(NCS_BGM_KAGI, SOUND_VOLUME_MAX, 0, OBJ_MIP_KEY_MUSIC_FADE_RESTORE, 0);
    DialogMessage::end_talk();
    g_camera->m_flags &= ~CAMERA_FLAG_SCRIPT_HOLD;
    m_player->m_state_flags &= ~PLAYER_SF_HELD_BY_MESSAGE;
    mark_for_destruction();
}

int daObj_Mip_Key_c::state_carried()
{
    daPly_c* other = m_player;
    unsigned char mode;
    FxVec3* player_pos;

    if (other == 0)
        return 1;

    player_pos = (&other->m_pos);
    FxVec3 v;
    v = *player_pos;
    v.y += FX32_CONST(200);
    approach_linear(m_pos.y, v.y, FX32_CONST(10));

    m_pos.x = v.x;
    m_pos.z = v.z;
    mode = g_msg_choice_result;

    switch (m_talk_state) {
        case TALK_STEP_START_JINGLE:
            if (!Audio::play_sub(
                        NCS_BGM_KAGI,
                        OBJ_MIP_KEY_VOLUME_DUCKED_JINGLE,
                        SOUND_VOLUME_MAX,
                        OBJ_MIP_KEY_MUSIC_FADE_DUCK,
                        0
                ))
                break;
            m_talk_state = TALK_STEP_WAIT_CHOICE;
        case TALK_STEP_WAIT_CHOICE:
            if (g_msg_box_open == 0) {
                if (mode == 1) {
                    sound_play_bank2_2_d(NCS_SE_SYS_QUIT_WITH_SAVE);
                    DialogMessage::display_saving(MSG_SAVING);
                    m_talk_state = TALK_STEP_WAIT_SAVED;
                } else if (mode == OBJ_MIP_KEY_CHOICE3_SAVE_MINIGAME) {
                    sound_play_bank2_2_d(NCS_SE_SYS_QUIT_WITH_SAVE);
                    DialogMessage::display_saving(MSG_SAVING);
                    m_talk_state = TALK_STEP_WAIT_SAVED_THEN_MINIGAME;
                } else if (mode == OBJ_MIP_KEY_CHOICE3_CONTINUE) {
                    sound_play_bank2_2_d(NCS_SE_SYS_MENU_DECIDE);
                    if (m_wait_for_talk) {
                        m_talk_state = TALK_STEP_WAIT_TALK_END;
                    } else {
                        finish_conversation();
                    }
                }
            }
            break;
        case TALK_STEP_WAIT_SAVED:
            if (g_msg_box_open == 0) {
                if (m_wait_for_talk) {
                    m_talk_state = TALK_STEP_WAIT_TALK_END;
                } else {
                    finish_conversation();
                }
            }
            break;
        case TALK_STEP_WAIT_SAVED_THEN_MINIGAME:
            if (g_msg_box_open == 0) {
                Audio::play_sub(NCS_BGM_KAGI, SOUND_VOLUME_MAX, 0, OBJ_MIP_KEY_MUSIC_FADE_RESTORE, 0);
                start_minigame_menu(1);
                DialogMessage::end_talk();
                mark_for_destruction();
            }
            break;
        case TALK_STEP_MESSAGE: {
            int shown;
            shown = m_player->show_message(*this, OBJ_MIP_KEY_MSG_STATE_CARRIED, 0, 1, 0);
            if (shown == 1) {
                m_wait_for_talk = 1;
                m_talk_state = TALK_STEP_START_JINGLE;
            }
        } break;
        case TALK_STEP_JINGLE_AND_CHOICE:
            if (Audio::play_sub(
                        NCS_BGM_KAGI,
                        OBJ_MIP_KEY_VOLUME_DUCKED_JINGLE,
                        SOUND_VOLUME_MAX,
                        OBJ_MIP_KEY_MUSIC_FADE_DUCK,
                        0
                )) {
                if (g_msg_box_open == 0) {
                    if (mode == 1) {
                        sound_play_bank2_2_d(NCS_SE_SYS_QUIT_WITH_SAVE);
                        DialogMessage::display_saving(MSG_SAVING);
                        m_talk_state = TALK_STEP_WAIT_SAVED;
                    } else if (mode == OBJ_MIP_KEY_CHOICE2_CONTINUE) {
                        sound_play_bank2_2_d(NCS_SE_SYS_MENU_DECIDE);
                        finish_conversation();
                    }
                }
            }
            break;
        case TALK_STEP_WAIT_TALK_END:
            if (m_player->has_finished_talking() == 1) {
                finish_conversation();
            }
            break;
    }
    return 1;
}

int daObj_Mip_Key_c::state_carried_enter()
{
    int kind;
    m_speed.x = 0;
    m_speed.y = 0;
    m_speed.z = 0;
    m_angle.x = 0;
    kind = m_key_kind;
    if (kind != OBJ_MIP_KEY_KIND_SPECIAL) {
        if (kind != OBJ_MIP_KEY_KIND_RABBIT_7) {
            collect_minigame_key(kind, m_player->create_param);
            m_player->set_no_control_state(PLAYER_NOCTRL_COLLECT, OBJ_MIP_KEY_MSG_MINIGAME_KEY, 1);
            m_talk_state = TALK_STEP_START_JINGLE;
        } else {
            g_save_block.file.file_flags |= FILE_FLAG_RABBIT_7_KEY_TAKEN;
            m_player->set_no_control_state(PLAYER_NOCTRL_COLLECT, OBJ_MIP_KEY_MSG_RABBIT_7_KEY, 1);
            m_talk_state = TALK_STEP_JINGLE_AND_CHOICE;
        }
    } else {
        g_save_block.file.file_flags |= OBJ_MIP_KEY_FLAGS1_SPECIAL_TAKEN;
        m_player->set_no_control_state(PLAYER_NOCTRL_COLLECT, OBJ_MIP_KEY_MSG_SPECIAL_KEY, 1);
        m_talk_state = TALK_STEP_JINGLE_AND_CHOICE;
    }
    return 1;
}

int daObj_Mip_Key_c::state_loose()
{
    FxVec3 v;
    FxVec3 output;
    FxVec3 pp;
    daPly_c* player;
    FxVec3* ppos;

    m_angle.x += DEG(22.5);
    if (m_state_timer != 0) {
        return 1;
    }
    player = closest_player();
    if (player == 0) {
        return 1;
    }

    ppos = &player->m_pos;
    v.x = 0;
    v.y = 0;
    v.z = 0;
    output.x = 0;
    output.y = 0;
    output.z = 0;
    pp.x = ppos->x;
    pp.y = ppos->y;
    pp.z = ppos->z;
    m_prev_angle.y = vec3_horz_angle(&m_pos, &pp);
    m_prev_angle.x = vec3_vert_angle(&m_pos, &pp);
    v.z = FX32_CONST(20);
    matrix4_x3_from_rotation_y(&g_scratch_mtx, m_prev_angle.y);
    matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_prev_angle.x);
    MTX_MultVec43(&v, &g_scratch_mtx, &output);
    approach_linear(m_speed.x, output.x, FX32_ONE);
    approach_linear(m_speed.y, output.y, FX32_ONE);
    approach_linear(m_speed.z, output.z, FX32_ONE);
    if (pp.y + FX32_CONST(100) > m_pos.y) {
        m_player = player;
        change_state(&s_mip_key_carried_state);
    }
    return 1;
}

int daObj_Mip_Key_c::state_loose_enter()
{
    m_state_timer = OBJ_MIP_KEY_STATE_LOOSE_ENTER_STATE_TIMER_FRAMES;
    m_speed.y = FX32_CONST(20);
    return 1;
}

int daObj_Mip_Key_c::change_state(RabbitKeyState* p)
{
    m_state = p;
    if (m_state->enter == 0)
        return 1;
    return (this->*m_state->enter)();
}

void daObj_Mip_Key_c::update_model_and_shadow()
{
    FxVec3 v;
    vec3_asr(&v, &m_pos, OBJ_MIP_KEY_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, v.x, v.y, v.z);
    matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    m_model.mat4x3 = g_scratch_mtx;
    matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x >> 3, (m_pos.y - FX32_CONST(50)) >> 3, m_pos.z >> 3);
    drop_shadow_rad_height(
            m_shadow_model, m_model.mat4x3, FX32_CONST(35), FX32_CONST(300), OBJ_MIP_KEY_SHADOW_ALPHA
    );
}

int daObj_Mip_Key_c::cleanup_resources()
{
    g_mip_key_model_file.release();
    return 1;
}

void daObj_Mip_Key_c::on_pending_destroy()
{ }

int daObj_Mip_Key_c::render()
{
    if (m_state == &s_mip_key_carried_state) {
        m_angle.y += OBJ_MIP_KEY_CARRIED_SPIN;
    }
    update_model_and_shadow();
    m_model.render(0);
    return 1;
}

int daObj_Mip_Key_c::behavior()
{
    dec_if_above0_short(&m_state_timer);
    if (m_state->execute)
        (this->*m_state->execute)();
    int next_speed = m_speed.y + m_vert_accel;
    int capped = m_terminal_velocity;
    if (next_speed >= capped)
        capped = next_speed;
    int saved_speed_z = m_speed.z;
    m_speed.y = capped;
    m_speed.z = saved_speed_z;
    update_pos_with_only_speed(0);
    return 1;
}

int daObj_Mip_Key_c::init_resources()
{
    BMDFile* f = dExtSimpleModel_c::load_file(g_mip_key_model_file);
    if (m_model.set_file(f, 1, -1) == 0)
        return 0;
    m_shadow_model.init_cylinder();
    m_key_kind = create_param & OBJ_MIP_KEY_KEY_KIND_PARAM_MASK;
    m_terminal_velocity = -FX32_CONST(60);
    m_mip_unique_id = 0;
    change_state(&s_mip_key_loose_state);
    return 1;
}

daObj_Mip_Key_c* da_obj_mip_key_c_class_init(void)
{
    return new daObj_Mip_Key_c();
}

extern "C" SpawnInfo<daObj_Mip_Key_c> g_profile_obj_mip_key = {
    da_obj_mip_key_c_class_init, 0x00e5, 0x0054, 0x00000002, 0x00064000, 0x00064000, 0x01000000, 0x01000000
};

RabbitKeyState s_mip_key_loose_state = { s_state_loose_enter_pmf, s_state_loose_pmf };
RabbitKeyState s_mip_key_carried_state = { s_state_carried_enter_pmf, s_state_carried_pmf };
