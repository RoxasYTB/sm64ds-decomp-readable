enum DAStarGateAssetId {
    ASSET_OBJ_STARGATE_BMD = 0x04a1
};

#include "game/actors/object/star_door.h"
#include "game/actor/spawn_params.h"
#include "game/player/player_actor.h"
#include "game/actors/object/door.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_simple.h"
#include "game/camera/camera.h"
#include "engine/math/approach.h"
#include "nitro/fx/fx_types.h"
#include "engine/save/save_section.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"
#include "game/player/player_dialog_ids.h"

#define STAR_GATE_ST_OPEN_CLOSE_MAIN_CLOSE_DOOR_TIMER_FRAMES 28
#define STAR_GATE_SPECIAL_STAR_COUNT 0x50
#define STAR_GATE_UNLOCKED_FLAG 0x8000
#define STAR_GATE_KUPPA_MSG 0x87
#define STAR_GATE_MSG_LAST_ARG_BOSS 2
#define STAR_GATE_ST_OPEN_CLOSE_MAIN_CLOSE_DOOR_TIMER_FRAMES_LIMIT 8

void play_bank3_sound_at_position(unsigned int soundID, const FxVec3* position);
extern "C" void change_area(int areaID);
void show_area(int areaID);
unsigned char count_stars(void);
void set_touch_screen_delay(void);
u8 is_area_showing(int areaID);
extern "C" {
int angle_delta(int a, int b);
}
extern u8 g_local_player_id;
extern dCamera_c* g_camera;
extern daPly_c* g_players[];
extern FxVec3 g_zero_vector3;

ModelFileRef g_obj_stargate_model_file(ASSET_OBJ_STARGATE_BMD);

extern VecFx32 s_star_gate_local_speed;
VecFx32 s_star_gate_local_speed;

daStarGate_c::MachineState daStarGate_c::s_state_wait = { 0, &daStarGate_c::st_wait_main };
daStarGate_c::MachineState daStarGate_c::s_state_talking_to_player
        = { &daStarGate_c::st_talking_to_player_init, &daStarGate_c::st_talking_to_player_main };
daStarGate_c::MachineState daStarGate_c::s_state_unlocking
        = { &daStarGate_c::st_unlocking_init, &daStarGate_c::st_unlocking_main };
daStarGate_c::MachineState daStarGate_c::s_state_open_close
        = { &daStarGate_c::st_open_close_init, &daStarGate_c::st_open_close_main };
daStarGate_c::MachineState daStarGate_c::s_state_stay_closed = { 0, &daStarGate_c::st_stay_closed_main };

DaStarGateInfo s_star_gate_infos[]
        = { { 12, 5, 28, 37 }, { 30, 6, 29, 38 }, { 50, 7, 30, 39 }, { 80, 8, 31, 36 } };

daStarGate_c* da_star_gate_c_class_init();

SpawnInfo<daStarGate_c> g_profile_star_gate
        = { da_star_gate_c_class_init, 0x0162, 0x0162, 0x00000002, 0x00096000, 0x00096000, 0x01f40000, 0 };

static inline int Abs(int v)
{
    return v < 0 ? -v : v;
}

daStarGate_c* da_star_gate_c_class_init()
{
    return new daStarGate_c();
}

inline u32 daStarGate_c::get_param1() const
{
    return create_param;
}

int daStarGate_c::init_resources()
{
    create_param = get_param1() >> 16;

    BMDFile* file = dExtSimpleModel_c::load_file(g_obj_stargate_model_file);
    if (!m_model.set_file(file, 1, 1))
        return 0;

    matrix4_x3_from_rotation_y(&m_model.mat4x3, m_angle.y);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
    change_state(&s_state_wait, g_players[g_local_player_id]);
    return 1;
}

int daStarGate_c::behavior()
{
    daPly_c* player = calculate_relative_player_pos();
    if (m_state->main != 0)
        (this->*(m_state->main))(player);
    return 1;
}

int daStarGate_c::render()
{
    if (is_area_showing((s8)m_angle.x) != 0 || is_area_showing((s8)m_angle.z) != 0) {
        matrix4_x3_from_rotation_y(&m_model.mat4x3, m_angle.y);
        m_model.mat4x3.t.x = (m_pos.x + m_speed.x) >> 3;
        m_model.mat4x3.t.y = (m_pos.y + m_speed.y) >> 3;
        m_model.mat4x3.t.z = (m_pos.z + m_speed.z) >> 3;
        m_model.render(0);

        matrix4_x3_from_rotation_y(&m_model.mat4x3, (s16)(m_angle.y + DEG(180)));
        m_model.mat4x3.t.x = (m_pos.x - m_speed.x) >> 3;
        m_model.mat4x3.t.y = (m_pos.y - m_speed.y) >> 3;
        m_model.mat4x3.t.z = (m_pos.z - m_speed.z) >> 3;
        m_model.render(0);
    }

    return 1;
}

void daStarGate_c::on_pending_destroy()
{ }

int daStarGate_c::cleanup_resources()
{
    g_obj_stargate_model_file.release();
    return 1;
}

bool daStarGate_c::change_state(MachineState* next_state, daPly_c* player)
{
    m_state = next_state;
    if (m_state->m_init_slot == 0)
        return true;
    return (this->*(m_state->m_init_slot))(player);
}

daPly_c* daStarGate_c::calculate_relative_player_pos()
{
    FxVec3 to_player;
    daPly_c* player = g_players[g_local_player_id];
    vec3_sub(&to_player, &player->m_pos, &m_pos);
    vec3_rotate_y_and_translate(&m_scale, &g_zero_vector3, -m_angle.y, &to_player);
    return player;
}

bool daStarGate_c::is_in_front_of_player(daPly_c* player)
{
    int a;
    if (Abs(m_scale.x) <= FX32_CONST(130) && Abs(m_scale.y) <= FX32_CONST(50)
        && Abs(m_scale.z) <= FX32_CONST(120)) {
        if (m_scale.z < 0)
            a = m_angle.y;
        else
            a = m_angle.y + DEG(180);
        if (angle_delta((short)a, player->m_angle.y) < DEG(45))
            return true;
    }
    return false;
}

void daStarGate_c::try_open_door(daPly_c* player)
{
    int a;
    int z = m_scale.z;
    if (z < 0)
        a = m_angle.y;
    else
        a = m_angle.y + DEG(180);
    if (player->try_enter_star_door(m_pos, a))
        change_state(&s_state_open_close, player);
    set_touch_screen_delay();
}

bool daStarGate_c::st_wait_main(daPly_c* player)
{
    DaStarGateInfo* entry;
    int is_special, not_enough_stars, is_mario, messageID;

    if (is_in_front_of_player(player)) {
        entry = &s_star_gate_infos[create_param];
        is_special = entry->numStars == STAR_GATE_SPECIAL_STAR_COUNT;
        not_enough_stars = count_stars() < entry->numStars;
        is_mario = g_save_block.file.m_character == PLAYER_CHAR_MARIO;

        if (!(g_save_block.file.file_flags & (STAR_GATE_UNLOCKED_FLAG << entry->save_flag))) {
            if (!is_special || (m_scale.z > 0 && (not_enough_stars || !is_mario))) {
                FxVec3 message_pos(m_pos.x, m_pos.y + FX32_CONST(180), m_pos.z);

                if (!(is_mario && !is_special && !not_enough_stars)) {
                    if (daDoor_c::is_kuppa_msg_bgm_over() == 0)
                        return true;
                    messageID = is_mario ? entry->not_enough_stars_msg_id : entry->not_mario_msg_id;
                    if (player->show_message(*this, messageID, &message_pos, 0, STAR_GATE_MSG_LAST_ARG_BOSS)
                        != 0) {
                        if (is_special)
                            player->open_big_door();
                        change_state(&s_state_talking_to_player, player);
                        return true;
                    }
                } else if (player->try_talk_to_door(1) != 0) {
                    change_state(&s_state_unlocking, player);
                    return true;
                }
            }
        }

        try_open_door(player);
    }
    return true;
}

bool daStarGate_c::st_talking_to_player_init(daPly_c*)
{
    play_bank3_sound_at_position(NCS_SE_SCT_KPP_MESSAGE_MUTE, &m_cam_space_pos);
    daDoor_c::start_kuppa_msg_bgm(STAR_GATE_KUPPA_MSG);
    return true;
}

bool daStarGate_c::st_talking_to_player_main(daPly_c* player)
{
    daDoor_c::update_kuppa_msg_bgm();
    if (player->get_talk_state() == PLAYER_TALK_NONE) {
        if (s_star_gate_infos[create_param].numStars == STAR_GATE_SPECIAL_STAR_COUNT) {
            try_open_door(player);
        } else if (!is_in_front_of_player(player)) {
            change_state(&s_state_stay_closed, player);
        }
    }
    return true;
}

bool daStarGate_c::st_unlocking_init(daPly_c* player)
{
    player->open_big_door();
    return true;
}

bool daStarGate_c::st_unlocking_main(daPly_c* player)
{
    if (!player->is_opening_door_with_star()) {
        DaStarGateInfo* entry = &s_star_gate_infos[create_param];
        s8 sh = entry->save_flag;
        g_save_block.file.file_flags |= STAR_GATE_UNLOCKED_FLAG << sh;
        try_open_door(player);
    }
    return true;
}

bool daStarGate_c::st_open_close_init(daPly_c*)
{
    show_area((s8)m_angle.x);
    show_area((s8)m_angle.z);
    g_camera->hold_for_script();
    m_terminal_velocity = -FX32_CONST(138);
    play_bank3_sound_at_position(NCS_SE_SCT_AUTODOOR_OPEN, &m_cam_space_pos);
    return true;
}

bool daStarGate_c::st_open_close_main(daPly_c* player)
{
    int ready;
    FxVec3 vec;
    int gy, gz, vd;

    ready = daDoor_c::fade_out_kuppa_msg_bgm();
    if (approach_linear(m_horz_speed, m_terminal_velocity, FX32_CONST(8)) != 0) {
        if (m_terminal_velocity != 0) {
            if (m_close_door_timer == 0) {
                m_close_door_timer = STAR_GATE_ST_OPEN_CLOSE_MAIN_CLOSE_DOOR_TIMER_FRAMES;
            } else if (dec_if_above0_byte(&m_close_door_timer) == 0) {
                m_terminal_velocity = 0;
                play_bank3_sound_at_position(NCS_SE_SCT_AUTODOOR_CLOSE, &m_cam_space_pos);
            } else if (m_close_door_timer == STAR_GATE_ST_OPEN_CLOSE_MAIN_CLOSE_DOOR_TIMER_FRAMES_LIMIT) {
                g_camera->go_behind_player(g_local_player_id);
            }
        } else if (ready != 0) {
            change_state(&s_state_wait, player);
            {
                int t;
                if (m_scale.z < 0)
                    t = m_angle.x;
                else
                    t = m_angle.z;
                t = (s8)t;
                player->m_area_id = t;
                change_area(t);
            }
        }
    }

    vd = m_horz_speed;
    gy = s_star_gate_local_speed.y;
    gz = s_star_gate_local_speed.z;
    s_star_gate_local_speed.x = vd;
    vec.x = vd;
    vec.z = gz;
    vec.y = gy;
    vec3_rotate_y_and_translate(&m_speed, &g_zero_vector3, m_angle.y, &vec);
    return true;
}

bool daStarGate_c::st_stay_closed_main(daPly_c* player)
{
    if (daDoor_c::fade_out_kuppa_msg_bgm())
        change_state(&s_state_wait, player);
    return true;
}
