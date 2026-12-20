enum DaCJugemCAssetId {
    ASSET_C_JUGEM_BMD = 0x02d7,
    ASSET_C_JUGEM_WAIT_BCA = 0x02d8,
    ASSET_C_JUGEM_WAIT_C_BTP = 0x02d9
};

#include "game/actors/npc/camera_lakitu.h"
#include "game/actor/spawn_params.h"
#include "game/game_common.h"
#include "engine/math/calc.h"
#include "game/actor/game_actor.h"
#include "game/player/player_actor.h"
#include "game/camera/camera.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/save/save_file.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/approach.h"
#include "engine/math/matrix_stack.h"

struct JugemVec3 {
    int x, y, z;
    JugemVec3(int a, int b, int c)
    {
        x = a;
        y = b;
        z = c;
    }
    JugemVec3(int a, int b, long c)
    {
        volatile int* cursor = &x;
        cursor[0] = a;
        cursor[1] = b;
        cursor[2] = c;
    }
    ~JugemVec3();
};

extern "C" {
int angle_delta(int a, int b);

void player_wake_up_for_opening(daPly_c* player);

extern dCamera_c* g_camera;
extern u8 g_msg_script_close_request;
extern u8 g_msg_state;
extern u8 g_show_touch_screen_arrows;
extern s8 g_current_sublevel;

extern ModelFileRef g_c_jugem_model_file;
extern AnimationFileRef g_c_jugem_wait_animation_file;
extern TexPatternFileRef g_c_jugem_wait_c_texture_sequence_file;
extern JugemVec3 s_jugem_home_pos;
extern JugemVec3 s_jugem_approach_target;

extern daC_Jugem_c::state_fn s_arrive_state[2];
extern daC_Jugem_c::state_fn s_intro_state[2];
extern daC_Jugem_c::state_fn s_turn_state[2];
extern daC_Jugem_c::state_fn s_guide_state[2];
extern daC_Jugem_c::state_fn s_hover_state[2];
extern daC_Jugem_c::state_fn s_hidden_state[2];
extern daC_Jugem_c::state_fn s_bob_state[2];
extern daC_Jugem_c::state_fn s_fly_to_player_state[2];
extern daC_Jugem_c::state_fn s_talk_state[2];
extern daC_Jugem_c::state_fn s_approach_state[2];
extern daC_Jugem_c::state_fn s_leave_state[2];

extern daC_Jugem_c::state_fn s_state_hover_init_pmf;
extern daC_Jugem_c::state_fn s_state_hover_main_pmf;
extern daC_Jugem_c::state_fn s_state_hidden_init_pmf;
extern daC_Jugem_c::state_fn s_state_hidden_main_pmf;
extern daC_Jugem_c::state_fn s_state_fly_to_player_init_pmf;
extern daC_Jugem_c::state_fn s_state_fly_to_player_main_pmf;
extern daC_Jugem_c::state_fn s_state_talk_init_pmf;
extern daC_Jugem_c::state_fn s_state_talk_main_pmf;
extern daC_Jugem_c::state_fn s_state_leave_init_pmf;
extern daC_Jugem_c::state_fn s_state_leave_main_pmf;
extern daC_Jugem_c::state_fn s_state_arrive_init_pmf;
extern daC_Jugem_c::state_fn s_state_arrive_main_pmf;
extern daC_Jugem_c::state_fn s_state_turn_init_pmf;
extern daC_Jugem_c::state_fn s_state_turn_main_pmf;
extern daC_Jugem_c::state_fn s_state_guide_init_pmf;
extern daC_Jugem_c::state_fn s_state_guide_main_pmf;
extern daC_Jugem_c::state_fn s_state_bob_init_pmf;
extern daC_Jugem_c::state_fn s_state_bob_main_pmf;
extern daC_Jugem_c::state_fn s_state_approach_init_pmf;
extern daC_Jugem_c::state_fn s_state_approach_main_pmf;
extern daC_Jugem_c::state_fn s_state_intro_init_pmf;
extern daC_Jugem_c::state_fn s_state_intro_main_pmf;
}
#include "menu/message/message_screen.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"
#include "game/player/player_dialog_ids.h"

#define JUGEM_POS_SHIFT 3
#define JUGEM_SHADOW_ALPHA 0xf
#define JUGEM_VARIANT_NONE 0xff
#define JUGEM_NO_STEP_LIMIT 0x10000000
#define JUGEM_INTRO_FRAMES 100
#define JUGEM_APPROACH_MIN_FRAMES 25
#define JUGEM_AUX_STEP 5
#define JUGEM_AUX_MAX 0x800
#define JUGEM_BOB_START_PHASE 0xa0
#define JUGEM_BOB_PHASE_STEP 0x500
#define JUGEM_BOB_WAKE_FRAME 50
#define JUGEM_BOB_SPEED_LOW 0x4000
#define JUGEM_BOB_SPEED_HIGH 0x8000
#define JUGEM_BOB_SPEED_UP_FRAME 75
#define JUGEM_BOB_FRAMES 120
#define JUGEM_TURN_WAKE_FRAME 90
#define JUGEM_TURN_NOD_FIRST 0x57
#define JUGEM_TURN_NOD_END 0x5b
#define JUGEM_TURN_FRAMES 120
#define JUGEM_ARRIVE_START_TIMER 121
#define JUGEM_LEAVE_FRAMES 70
#define JUGEM_FLY_FRAMES 40
#define JUGEM_MSG_WAKE_UP 2
#define JUGEM_MSG_GREETING 3
#define JUGEM_MSG_ARRIVE 1
#define JUGEM_MSG_TALK 0x182
#define JUGEM_GUIDE_OPEN_FIRST_MSG 1
#define JUGEM_GUIDE_WAKE_PLAYER 20
#define JUGEM_GUIDE_CLOSE_FIRST_MSG 40
#define JUGEM_GUIDE_OPEN_SECOND_MSG 140
#define JUGEM_GUIDE_CLOSE_SECOND_MSG 238
#define JUGEM_GUIDE_END 240
#define JUGEM_ARRIVE_OPEN_MSG 120
#define JUGEM_ARRIVE_UNMUTE 130
#define JUGEM_ARRIVE_CLOSE_MSG 180
#define JUGEM_ARRIVE_END 210
#define JUGEM_TALK_WAIT_PAGE 2
#define JUGEM_TALK_WAIT_CLOSE 3
#define JUGEM_TALK_WAIT_HELD 4

#pragma defer_codegen off

daC_Jugem_c::~daC_Jugem_c()
{ }

int daC_Jugem_c::state_intro_main()
{
    dCamera_c* cam = g_camera;
    FxVec3 look, pos;
    cam->hold_for_script();
    look.x = -FX32_CONST(1200);
    look.y = FX32_CONST(415);
    look.z = FX32_CONST(6800);
    pos.x = -FX32_CONST(1200);
    pos.y = FX32_CONST(592);
    pos.z = FX32_CONST(7500);
    approach_linear(m_cam_look, look, FX32_CONST(112));
    cam->set_look_at(m_cam_look);
    cam->set_pos(m_cam_pos);
    ::vec3_dist(&m_cam_look, &look);
    m_timer++;
    if (m_timer > JUGEM_INTRO_FRAMES) {
        if (Audio::play_sub(NCS_BGM_WAKEUP, SOUND_VOLUME_MAX, 0, FX32_CONST(7.1333), false) != 0) {
            cam->m_flags &= ~CAMERA_FLAG_SCRIPT_HOLD;
            m_horz_speed = 0;
            m_timer = 0;
            m_aux_counter = 0;
            m_speed.x = 0;
            m_speed.y = 0;
            m_speed.z = 0;
            m_angle.x = 0;
            daPly_c* player = closest_player();
            if (player != 0) {
                (player)->start_walk();
                g_save_block.file.event_flags |= FILE_EVENT_INTRO_DONE;
            }
            set_state(s_hidden_state);
        }
    }
    return 1;
}

int daC_Jugem_c::state_intro_init()
{
    m_hidden = 1;
    m_timer = 0;
    return 1;
}

int daC_Jugem_c::state_approach_main()
{
    FxVec3 v[3];
    dCamera_c* cam;
    int spd;
    int len;

    cam = g_camera;
    cam->hold_for_script();
    m_sfx_handle = Audio::play_long(m_sfx_handle, NCS_SEQARC_SCENE, NCS_SE_SCL_JGM_FLY, m_cam_space_pos, 0);
    approach_linear(
            m_angle.y, ::vec3_horz_angle(&m_pos, (const FxVec3*)&s_jugem_approach_target), DEG(2.812)
    );
    approach_linear(m_angle.x, vec3_vert_angle(&m_pos, (const FxVec3*)&s_jugem_approach_target), DEG(2.812));
    approach_linear(m_horz_speed, FX32_CONST(40), FX32_CONST(2));
    approach_linear(
            m_prev_angle.y,
            ::vec3_horz_angle(&m_pos, (const FxVec3*)&s_jugem_approach_target),
            (s16)m_aux_counter
    );
    m_angle.y = m_prev_angle.y;
    m_aux_counter += JUGEM_AUX_STEP;
    if (m_aux_counter > JUGEM_AUX_MAX)
        m_aux_counter = JUGEM_AUX_MAX;
    m_timer += 1;
    if (m_timer < JUGEM_APPROACH_MIN_FRAMES)
        return 1;
    v[1].x = -FX32_CONST(1292);
    v[1].y = FX32_CONST(277);
    v[1].z = FX32_CONST(7445);
    spd = m_horz_speed >> 1;
    approach_linear(m_cam_look, m_pos, spd);
    approach_linear(m_cam_pos, v[1], spd);
    cam->set_look_at(m_cam_look);
    cam->set_pos(m_cam_pos);
    vec3_sub(&v[2], &m_pos, (const FxVec3*)&s_jugem_approach_target);
    len = VEC_Mag(&v[2]);
    if (len == 0 || len < FX32_CONST(2000))
        set_state(s_intro_state);
    return 1;
}

int daC_Jugem_c::state_approach_init()
{
    FxVec3 look, pos;
    dCamera_c* cam;
    m_horz_speed = 0;
    m_timer = 0;
    m_aux_counter = 0;
    m_unused_approach_word = 0;
    cam = g_camera;
    cam->hold_for_script();
    m_cam_look.x = -FX32_CONST(921);
    m_cam_look.y = FX32_CONST(1770);
    m_cam_look.z = FX32_CONST(4626);
    m_cam_pos.x = -FX32_CONST(1179);
    m_cam_pos.y = FX32_CONST(469);
    m_cam_pos.z = FX32_CONST(6140);
    cam->set_look_at(m_cam_look);
    cam->set_pos(m_cam_pos);
    m_aux_counter = JUGEM_BOB_START_PHASE;
    m_pos.x = s_jugem_home_pos.x;
    m_pos.y = s_jugem_home_pos.y;
    m_pos.z = s_jugem_home_pos.z;
    return 1;
}

int daC_Jugem_c::state_bob_main()
{
    daPly_c* pl = closest_player();
    if (pl == 0)
        return 1;

    m_timer += 1;
    m_aux_counter += JUGEM_BOB_PHASE_STEP;

    approach_linear(
            m_pos.y,
            FX_MUL(FX_SinIdx((u16)(s16)m_aux_counter >> 4), FX32_CONST(26)) + m_target.y,
            JUGEM_NO_STEP_LIMIT
    );

    if (m_timer == JUGEM_BOB_WAKE_FRAME) {
        pl->start_opening_wait();
    }
    m_angle.y = DEG(135);
    m_prev_angle.y = m_angle.y;
    {
        int bob_speed = JUGEM_BOB_SPEED_LOW;
        if (m_timer >= JUGEM_BOB_SPEED_UP_FRAME)
            bob_speed = JUGEM_BOB_SPEED_HIGH;
        approach_linear(m_horz_speed, bob_speed, FX32_ONE);
    }

    m_sfx_handle = Audio::play_long(m_sfx_handle, NCS_SEQARC_SCENE, NCS_SE_SCL_JGM_FLY, m_cam_space_pos, 0);

    if (m_timer > JUGEM_BOB_FRAMES) {
        m_angle.y = DEG(90);
        m_prev_angle.y = m_angle.y;
        set_state(s_approach_state);
    }
    return 1;
}

int daC_Jugem_c::state_bob_init()
{
    FxVec3 look, pos;
    dCamera_c* cam;
    m_timer = 0;
    m_aux_counter = 0;
    m_pos.x = -FX32_CONST(1440);
    m_pos.y = FX32_CONST(704);
    m_pos.z = FX32_CONST(7279);
    m_target.x = m_pos.x;
    m_target.y = m_pos.y;
    m_target.z = m_pos.z;
    cam = g_camera;
    cam->hold_for_script();
    look.x = -FX32_CONST(772);
    look.y = FX32_CONST(961);
    look.z = FX32_CONST(7287);
    pos.x = -FX32_CONST(1344);
    pos.y = FX32_CONST(225);
    pos.z = FX32_CONST(6628);
    cam->set_look_at(look);
    cam->set_pos(pos);
    m_horz_speed = 0;
    return 1;
}

int daC_Jugem_c::state_guide_main()
{
    daPly_c* cursor = closest_player();
    if (cursor == 0)
        return 1;
    m_timer += 1;
    switch (m_timer) {
        case JUGEM_GUIDE_OPEN_FIRST_MSG:
            DialogMessage::open_message(JUGEM_MSG_WAKE_UP);
            break;
        case JUGEM_GUIDE_WAKE_PLAYER:
            (cursor)->start_opening_wake_up();
            break;
        case JUGEM_GUIDE_CLOSE_FIRST_MSG:
            g_msg_script_close_request = 1;
            break;
        case JUGEM_GUIDE_OPEN_SECOND_MSG:
            DialogMessage::open_message(JUGEM_MSG_GREETING);
            break;
        case JUGEM_GUIDE_CLOSE_SECOND_MSG:
            g_msg_script_close_request = 1;
            break;
        case JUGEM_GUIDE_END: {
            s16 a = m_saved_angle_y;
            s16 b;
            cursor->m_angle.x = 0;
            cursor->m_angle.y = a;
            cursor->m_angle.z = 0;
            b = m_saved_angle_y;
            cursor->m_prev_angle.x = 0;
            cursor->m_prev_angle.y = b;
            cursor->m_prev_angle.z = 0;
            set_state(s_bob_state);
        } break;
    }
    return 1;
}

int daC_Jugem_c::state_guide_init()
{
    m_talk_player = 0;
    m_timer = 0;
    return 1;
}

int daC_Jugem_c::state_turn_main()
{
    daPly_c* cursor = closest_player();
    if (!cursor)
        return 1;
    {
        short v = m_angle.y;
        short w = v + DEG(180);
        cursor->m_angle.x = 0;
        cursor->m_angle.y = w;
        cursor->m_angle.z = 0;
        m_timer += 1;
    }
    if (m_timer == JUGEM_TURN_WAKE_FRAME)
        player_wake_up_for_opening(cursor);
    {
        int s = m_timer;
        if (s > JUGEM_TURN_NOD_FIRST && s < JUGEM_TURN_NOD_END)
            approach_linear(m_angle.x, DEG(45), DEG(5.625));
        else
            approach_linear(m_angle.x, DEG(22.5), DEG(5.625));
    }
    if (m_timer > JUGEM_TURN_FRAMES)
        set_state(s_guide_state);
    return 1;
}

int daC_Jugem_c::state_turn_init()
{
    FxVec3 look, pos;
    dCamera_c* cam;
    m_timer = 0;
    m_talk_player = 0;
    m_angle.z = 0;
    cam = g_camera;
    cam->hold_for_script();
    look.x = -FX32_CONST(1315);
    look.y = FX32_CONST(382);
    look.z = FX32_CONST(6697);
    pos.x = -FX32_CONST(1452);
    pos.y = FX32_CONST(500);
    pos.z = FX32_CONST(7375);
    cam->set_look_at(look);
    cam->set_pos(pos);
    return 1;
}

int daC_Jugem_c::state_arrive_main()
{
    daPly_c* cursor = closest_player();
    if (cursor == 0)
        return 1;
    {
        short t = m_angle.y + DEG(180);
        cursor->m_angle.x = 0;
        cursor->m_angle.y = t;
        cursor->m_angle.z = 0;
    }
    m_angle.y = horz_angle_to_c_player();
    m_hidden = 0;
    m_angle.x = DEG(22.5);
    m_angle.z = DEG(11.25);
    m_timer += 1;
    Audio::play_sub(NCS_BGM_WAKEUP, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(21.4), false);
    switch (m_timer) {
        case 1:
            cursor->m_mute_sleep_voice = 1;
            break;
        case JUGEM_ARRIVE_OPEN_MSG:
            DialogMessage::open_message(JUGEM_MSG_ARRIVE);
            break;
        case JUGEM_ARRIVE_UNMUTE:
            cursor->m_mute_sleep_voice = 0;
            break;
        case JUGEM_ARRIVE_CLOSE_MSG:
            g_msg_script_close_request = 1;
            break;
        case JUGEM_ARRIVE_END:
            set_state(s_turn_state);
            break;
    }
    return 1;
}

int daC_Jugem_c::state_arrive_init()
{
    FxVec3 look, pos;
    dCamera_c* cam;
    daPly_c* player;
    m_target.x = -FX32_CONST(1440);
    m_target.y = FX32_CONST(448);
    m_target.z = FX32_CONST(6758);
    player = closest_player();
    if (player) {
        m_saved_angle_y = player->m_angle.y;
        player->fall_asleep();
    }
    cam = g_camera;
    cam->hold_for_script();
    look.x = -FX32_CONST(1917);
    look.y = FX32_CONST(751);
    look.z = FX32_CONST(6710);
    pos.x = -FX32_CONST(1256);
    pos.y = FX32_CONST(396);
    pos.z = FX32_CONST(6793);
    cam->set_look_at(look);
    cam->set_pos(pos);
    m_state_timer = JUGEM_ARRIVE_START_TIMER;
    m_pos.x = m_target.x;
    m_pos.y = m_target.y;
    m_pos.z = m_target.z;
    m_talk_player = 0;
    return 1;
}

int daC_Jugem_c::state_leave_main()
{
    approach_linear(m_prev_angle.y, ::vec3_horz_angle(&m_pos, &m_target), DEG(11.25));
    approach_linear(m_angle.y, m_prev_angle.y, DEG(11.25));
    m_sfx_handle = Audio::play_long(m_sfx_handle, NCS_SEQARC_SCENE, NCS_SE_SCL_JGM_FLY, m_cam_space_pos, 0);
    if (angle_delta(m_prev_angle.y, ::vec3_horz_angle(&m_pos, &m_target)) < DEG(45)) {
        vec3_approach_horz(&m_pos, &m_target, FX32_CONST(30));
        approach_linear(m_pos.y, m_target.y, FX32_CONST(30));
    }
    if (m_state_timer == 0) {
        if (Audio::play_sub(NCS_BGM_JUGEMU, SOUND_VOLUME_MAX, 0, FX32_CONST(7.1333), 0) != 0) {
            if (m_talk_player->has_finished_talking() == 1) {
                mark_for_destruction();
                g_show_touch_screen_arrows = 0;
            }
        }
    }
    return 1;
}

int daC_Jugem_c::state_leave_init()
{
    short r3 = m_angle.y;
    m_prev_angle.y = r3;
    m_state_timer = JUGEM_LEAVE_FRAMES;
    return 1;
}

int daC_Jugem_c::state_talk_main()
{
    approach_linear(m_angle.y, horz_angle_to_c_player(), DEG(11.25));
    switch (m_talk_step) {
        case 0:
            m_talk_player->m_state_flags |= PLAYER_SF_RELEASE_NO_CONTROL;
            if (m_talk_player->show_message(*this, JUGEM_MSG_TALK, &m_pos, 1, 0) == 1) {
                m_talk_step += 1;
            }
            break;
        case 1:
            if (g_msg_state == MSG_STATE_WAIT_PAGE) {
                m_talk_step += 1;
            }
            break;
        case JUGEM_TALK_WAIT_PAGE:
            if (g_msg_state == MSG_STATE_WAIT_PAGE)
                break;
            sound_play_bank2_2_d(NCS_SE_SYS_WATCH_LOWER);
            g_show_touch_screen_arrows = 1;
            {
                m_talk_step += 1;
            }
            break;
        case JUGEM_TALK_WAIT_CLOSE:
            if (g_msg_state == MSG_STATE_CLOSED) {
                m_talk_step += 1;
            }
            break;
        case JUGEM_TALK_WAIT_HELD:
            if (m_talk_player->get_talk_state() == PLAYER_TALK_HELD)
                set_state(s_leave_state);
            break;
    }
    return 1;
}

int daC_Jugem_c::state_talk_init()
{
    SaveSection* save = &g_save_block;
    save->file.event_flags |= FILE_EVENT_LAKITU_TALK_DONE;
    m_talk_step = 0;
    return 1;
}

int daC_Jugem_c::state_fly_to_player_main()
{
    FxVec3 input;
    FxVec3 output;
    daPly_c* cursor;

    cursor = closest_player();
    if (cursor == 0) {
        return 1;
    }

    cursor->m_state_target = m_pos;

    if (m_state_timer == 0) {
        Audio::play_sub(NCS_BGM_JUGEMU, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(21.4), 0);
    }

    m_sfx_handle = Audio::play_long(m_sfx_handle, NCS_SEQARC_SCENE, NCS_SE_SCL_JGM_FLY, m_cam_space_pos, 0);

    input.x = 0;
    input.y = 0;
    input.z = 0;
    output.x = 0;
    output.y = 0;
    output.z = 0;
    input.z = FX32_CONST(200);
    matrix4_x3_from_rotation_y(&g_scratch_mtx, 0);
    MTX_MultVec43(&input, &g_scratch_mtx, &output);
    output.x += cursor->m_pos.x;
    output.y += cursor->m_pos.y + FX32_CONST(112);
    output.z += cursor->m_pos.z;

    approach_linear(m_pos, output, FX32_CONST(20));
    approach_linear(m_prev_angle.y, ::vec3_horz_angle(&m_pos, &output), DEG(11.25));
    m_angle.y = m_prev_angle.y;

    if (::vec3_dist(&m_pos, &output) < FX32_CONST(20)) {
        m_talk_player = cursor;
        set_state(s_talk_state);
    }

    return 1;
}

int daC_Jugem_c::state_fly_to_player_init()
{
    m_pos.z = FX32_CONST(600);
    m_timer = 0;
    m_state_timer = JUGEM_FLY_FRAMES;
    return 1;
}

int daC_Jugem_c::state_hidden_main()
{
    daPly_c* cursor = closest_player();
    if (cursor != 0) {
        VecFx32 v = *(VecFx32*)&cursor->m_pos;
        if ((g_save_block.file.event_flags & FILE_EVENT_KEY_DOOR_5_MESSAGE_SHOWN) != 0
            && v.z > -FX32_CONST(40)
            && cursor->set_no_control_state(PLAYER_NOCTRL_HEAD_TRACK_TARGET, -1, 0) != 0) {
            cursor->m_state_target = m_pos;
            *(VecFx32*)&m_pos = v;
            m_pos.x -= FX32_CONST(1000);
            m_pos.y = cursor->m_ground_y + FX32_CONST(1000);
            m_target.x = m_pos.x;
            m_target.y = m_pos.y;
            m_target.z = m_pos.z;
            m_hidden = 0;
            set_state(s_fly_to_player_state);
        }
    }
    return 1;
}

int daC_Jugem_c::state_hidden_init()
{
    m_hidden = 1;
    return 1;
}

int daC_Jugem_c::state_hover_main()
{
    FxVec3 input, output, plpos;
    dCamera_c* cam;
    FxVec3* src;
    daPly_c* cursor;

    cam = g_camera;
    input.x = 0;
    input.y = 0;
    input.z = 0;
    output.x = 0;
    output.y = 0;
    output.z = 0;
    src = &cam->pos;
    plpos.x = src->x;
    plpos.y = src->y;
    plpos.z = src->z;
    if (g_current_sublevel == SUBLEVEL_EX_LUIGI) {
        m_pos.x = 0;
    } else {
        m_pos.x = FX32_CONST(4230);
        if (m_aux_counter == 0) {
            cursor = closest_player();
            if (cursor != 0 && cursor->m_pos.x > FX32_CONST(4230)) {
                spawn_sound_obj(0);
                m_aux_counter = 1;
            }
        }
    }
    m_pos.y = plpos.y;
    m_pos.z = plpos.z;
    input.z = ::vec3_horz_dist(&plpos, &m_pos);
    matrix4_x3_from_rotation_y(&g_scratch_mtx, ::vec3_horz_angle(&plpos, &m_pos));
    MTX_MultVec43(&input, &g_scratch_mtx, &output);
    m_pos.x += output.x;
    if (g_current_sublevel == SUBLEVEL_EX_LUIGI) {
        if (m_pos.x > FX32_CONST(1950)) {
            m_pos.x = FX32_CONST(1950);
        }
    }
    m_pos.z += output.z;
    m_prev_angle.y = DEG(180) - cam->m_angle_y;
    m_prev_angle.x = -cam->m_angle_x;
    return 1;
}

int daC_Jugem_c::state_hover_init()
{
    return 1;
}

int daC_Jugem_c::set_state(state_fn* record)
{
    m_state = record;
    state_fn* q = m_state;
    if (*q == 0)
        return 1;
    return (this->**q)();
}

void daC_Jugem_c::update_shadow()
{
    FxVec3 v;
    vec3_asr(&v, &m_pos, JUGEM_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, v.x, v.y, v.z);
    matrix4_x3_apply_in_place_to_rotation_zxy_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    m_anm_model1.mat4x3 = g_scratch_mtx;
    matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x >> 3, (m_pos.y - FX32_CONST(56)) >> 3, m_pos.z >> 3);
    m_shadow_mat1 = g_scratch_mtx;
    drop_shadow_rad_height(
            m_shadow_model1, m_shadow_mat1, FX32_CONST(70), FX32_CONST(600), JUGEM_SHADOW_ALPHA
    );
}

void daC_Jugem_c::update_shadow_player()
{
    FxVec3 cursor;
    FxVec3 zero_vec;
    FxVec3 offset_vec;
    FxVec3 pp;
    FxVec3 t;
    daPly_c* pl;
    int shadow_height, shadow_radius;
    signed char lvl;
    FxVec3* ps;

    vec3_asr(&t, &m_pos, JUGEM_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, t.x, t.y, t.z);
    matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    m_anm_model1.mat4x3 = g_scratch_mtx;

    matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x >> 3, (m_pos.y - FX32_CONST(56)) >> 3, m_pos.z >> 3);
    m_shadow_mat1 = g_scratch_mtx;

    drop_shadow_rad_height(
            m_shadow_model1, m_shadow_mat1, FX32_CONST(70), FX32_CONST(600), JUGEM_SHADOW_ALPHA
    );

    pl = closest_player();
    if (pl == 0)
        return;

    lvl = g_current_sublevel;
    cursor.x = 0;
    cursor.y = 0;
    cursor.z = 0;
    zero_vec.x = 0;
    zero_vec.y = 0;
    zero_vec.z = 0;
    offset_vec.x = 0;
    offset_vec.y = 0;
    offset_vec.z = 0;
    ps = &pl->m_pos;
    pp.x = ps->x;
    pp.y = ps->y;
    pp.z = ps->z;
    if (lvl == SUBLEVEL_EX_LUIGI) {
        cursor.x = 0;
    } else {
        cursor.x = FX32_CONST(4230);
    }
    cursor.y = pp.y;
    cursor.z = pp.z;

    zero_vec.z = ::vec3_horz_dist(&pp, &cursor);
    {
        short ang = ::vec3_horz_angle(&pp, &cursor);
        matrix4_x3_from_rotation_y(&g_scratch_mtx, ang);
    }
    MTX_MultVec43(&zero_vec, &g_scratch_mtx, &offset_vec);

    cursor.x = cursor.x + offset_vec.x;
    cursor.y = pp.y;
    cursor.z = cursor.z + offset_vec.z;
    matrix4_x3_from_translation(&g_scratch_mtx, cursor.x >> 3, cursor.y >> 3, cursor.z >> 3);

    pl->get_shadow_size(&shadow_height, &shadow_radius);

    m_shadow_mat2 = g_scratch_mtx;
    drop_shadow_rad_height(m_shadow_model2, m_shadow_mat2, shadow_radius, shadow_height, JUGEM_SHADOW_ALPHA);
}

int daC_Jugem_c::cleanup_resources()
{
    g_c_jugem_model_file.release();
    g_c_jugem_wait_animation_file.release();
    g_c_jugem_wait_c_texture_sequence_file.release();
    return 1;
}

void daC_Jugem_c::on_pending_destroy()
{ }

int daC_Jugem_c::render()
{
    if (m_hidden == 1)
        return 1;
    m_texture_sequence.refresh_frame(m_anm_model1.data);
    m_anm_model1.render(0);
    return 1;
}

int daC_Jugem_c::behavior()
{
    dec_if_above0_short(&m_state_timer);
    if (m_state[1])
        (this->*m_state[1])();
    update_pos(0);
    m_anm_model1.advance();
    m_texture_sequence.advance();
    if (m_state == s_hover_state) {
        m_angle.x = m_prev_angle.x;
        m_angle.y = m_prev_angle.y;
        m_angle.z = m_prev_angle.z;
    }
    if (m_state == s_hidden_state)
        return 1;
    if (m_variant == 0)
        update_shadow_player();
    else
        update_shadow();
    return 1;
}

int daC_Jugem_c::init_resources()
{
    BMDFile* bmd = dExtSimpleModel_c::load_file(g_c_jugem_model_file);
    m_anm_model1.set_file(bmd, 1, -1);
    dExtFrameCtrl_c::load_file(g_c_jugem_wait_animation_file);
    dExtAnmTexPat_c::load_file(g_c_jugem_wait_c_texture_sequence_file);
    m_shadow_model1.init_cylinder();
    m_shadow_model2.init_cylinder();
    dExtAnmTexPat_c::prepare(
            *(BMDFile*)g_c_jugem_model_file.file_ptr,
            *(BTPFile*)g_c_jugem_wait_c_texture_sequence_file.file_ptr
    );
    m_anm_model1.set_anim((BCAFile*)g_c_jugem_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_texture_sequence.set_file(
            *(BTPFile*)g_c_jugem_wait_c_texture_sequence_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
    );
    m_anm_model1.speed = FX32_ONE;
    m_variant = create_param & JUGEM_VARIANT_NONE;
    if (m_variant == JUGEM_VARIANT_NONE)
        m_variant = 0;
    switch (m_variant) {
        case 0:
            set_state(s_hover_state);
            break;
        case 1: {
            int v = g_save_block.file.event_flags;
            if (v & FILE_EVENT_LAKITU_TALK_DONE)
                return 0;
            if (v & FILE_EVENT_KEY_DOOR_5_MESSAGE_SHOWN)
                g_save_block.file.event_flags = v & ~FILE_EVENT_KEY_DOOR_5_MESSAGE_SHOWN;
            m_hidden = 1;
            if (!(g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE))
                set_state(s_arrive_state);
            else
                set_state(s_hidden_state);
        } break;
    }
    return 1;
}

daC_Jugem_c* da_c_jugem_c_class_init(void)
{
    return new daC_Jugem_c();
}

extern "C" SpawnInfo<daC_Jugem_c> g_profile_c_jugem
        = { da_c_jugem_c_class_init, 0x00eb, 0x005a, 0, 0x00064000, 0x0012c000, 0x01000000, 0x01000000 };

ModelFileRef g_c_jugem_model_file(ASSET_C_JUGEM_BMD);
AnimationFileRef g_c_jugem_wait_animation_file(ASSET_C_JUGEM_WAIT_BCA);
TexPatternFileRef g_c_jugem_wait_c_texture_sequence_file(ASSET_C_JUGEM_WAIT_C_BTP);
daC_Jugem_c::state_fn s_hover_state[2] = { s_state_hover_init_pmf, s_state_hover_main_pmf };
daC_Jugem_c::state_fn s_hidden_state[2] = { s_state_hidden_init_pmf, s_state_hidden_main_pmf };
daC_Jugem_c::state_fn s_fly_to_player_state[2]
        = { s_state_fly_to_player_init_pmf, s_state_fly_to_player_main_pmf };
daC_Jugem_c::state_fn s_talk_state[2] = { s_state_talk_init_pmf, s_state_talk_main_pmf };
daC_Jugem_c::state_fn s_leave_state[2] = { s_state_leave_init_pmf, s_state_leave_main_pmf };
daC_Jugem_c::state_fn s_arrive_state[2] = { s_state_arrive_init_pmf, s_state_arrive_main_pmf };
daC_Jugem_c::state_fn s_turn_state[2] = { s_state_turn_init_pmf, s_state_turn_main_pmf };
daC_Jugem_c::state_fn s_guide_state[2] = { s_state_guide_init_pmf, s_state_guide_main_pmf };
daC_Jugem_c::state_fn s_bob_state[2] = { s_state_bob_init_pmf, s_state_bob_main_pmf };
daC_Jugem_c::state_fn s_approach_state[2] = { s_state_approach_init_pmf, s_state_approach_main_pmf };
daC_Jugem_c::state_fn s_intro_state[2] = { s_state_intro_init_pmf, s_state_intro_main_pmf };
JugemVec3 s_jugem_home_pos(-0x640000, 0x378000, 0x1670000);
JugemVec3 s_jugem_approach_target(0, 0x4d8000, (long)-0x104000);
