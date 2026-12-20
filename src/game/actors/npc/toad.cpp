#include "game/game_common.h"
#include "game/actors/npc/toad.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "menu/message/message_screen.h"
#include "engine/collision/hitbox.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/math/approach.h"
#include "game/actor/spawn_params.h"
#include "engine/math/matrix_stack.h"
#include "engine/save/save_section.h"
#include "audio/sound_player.h"
#include "engine/math/calc.h"
#include "game/stage/area_ids.h"
#include "audio/sound_ids.h"

#define KINOPIO_POLYGON_ID 0x16

#define KINOPIO_OPACITY_FULL 0xff
#define KINOPIO_OPACITY_FAR 60
#define KINOPIO_OPACITY_STEP 6
#define KINOPIO_HEAD_JOINT 5
#define KINOPIO_CAP_OFFSET_Z (-FX32_CONST(0.625))
#define KINOPIO_HEAD_YAW_STEP 0x250
#define KINOPIO_ALL_RABBITS_CAUGHT 0x1c
#define KINOPIO_MSG_ALL_RABBITS_CAUGHT 0x134
#define KINOPIO_MSG_RABBITS_MISSING 0x133
#define KINOPIO_MSG_CAP_BASE 0xb0a
#define KINOPIO_STAR_PARAM_FLAG 0x20
#define KINOPIO_CAP_TYPE_TAKEN 0x13
#define KINOPIO_CAP_TYPE_DORMANT 0xd
#define KINOPIO_CAP_CHARACTER_SHIFT 8
#define KINOPIO_MSG_UNSET 0xffff
#define KINOPIO_MSG_STAR_0 0xaf5
#define KINOPIO_MSG_STAR_1 0xaf7
#define KINOPIO_MSG_STAR_2 0xaf9
#define KINOPIO_BGM_RATE FX32_CONST(7.1333)

#define KINOPIO_SHADOW_ALPHA 15

#define STATE_WAIT 0
#define STATE_TALK 1

#define ACTOR_STAR 178
#define ACTOR_PLAYER 191
#define ACTOR_OBJ_MARIO_CAP 269

struct BCAFile;
struct BMDFile;

extern daKinopio_c::MachineState s_kinopio_states[2];

enum DaKinopioCAssetId {
    ASSET_KINOPIO_BMD = 0x035c,
    ASSET_KINOPIO_WAIT1_BCA = 0x035d,
    ASSET_KINOPIO_WAIT2_BCA = 0x035e
};

ModelFileRef g_kinopio_model_file(ASSET_KINOPIO_BMD);
AnimationFileRef g_kinopio_idle_anim_file(ASSET_KINOPIO_WAIT1_BCA);
AnimationFileRef g_kinopio_talk_anim_file(ASSET_KINOPIO_WAIT2_BCA);

extern "C" {
extern const u8 s_star_requirements[4] = { 20, 40, 60, 0 };

extern ModelFileRef g_mario_cap_model_file;
extern ModelFileRef g_luigi_cap_model_file;
extern ModelFileRef g_wario_cap_model_file;

extern s8 g_current_sublevel;

s32 angle_delta(s32 a, s32 b);

int is_cap_held_by_toad(void);
int object_message_id_to_actual_message_id(s16 id);
}
int num_rabbits_caught(void);
int is_star_collected_in_cur_level(int star_id);
u8 count_stars(void);

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

#pragma defer_codegen off

daKinopio_c::~daKinopio_c()
{ }

int daKinopio_c::get_message_id()
{
    daPly_c* player = m_talk_player;
    u16 messageID = mMessageID;

    if (g_current_sublevel == SUBLEVEL_PLAYROOM) {
        int state = num_rabbits_caught();
        switch (state) {
            case KINOPIO_ALL_RABBITS_CAUGHT:
                return KINOPIO_MSG_ALL_RABBITS_CAUGHT;
            case 0: {
                int message = object_message_id_to_actual_message_id(messageID);
                int sum = message + player->create_param;
                return (u16)sum;
            }
            default:
                return KINOPIO_MSG_RABBITS_MISSING;
        }
    }

    if (m_variant == 1 && is_cap_held_by_toad() != 0) {
        int player_param = player->create_param;
        int message = KINOPIO_MSG_CAP_BASE;
        message += player_param;
        return object_message_id_to_actual_message_id((u16)message);
    }

    int message = object_message_id_to_actual_message_id(messageID);
    int sum = message + player->create_param;
    return (u16)sum;
}

void daKinopio_c::st_talk_main()
{
    daPly_c* player;
    int messageID;
    s16 angle_to_player;
    FxVec3 player_pos;
    FxVec3 message_pos;
    FxVec3 star_pos;
    int talk_state;

    player = m_talk_player;
    messageID = get_message_id();
    {
        FxVec3* pos = &player->m_pos;
        player_pos.x = pos->x;
        player_pos.y = pos->y;
        player_pos.z = pos->z;
    }
    angle_to_player = vec3_horz_angle(&m_pos, &player_pos);
    talk_state = player->get_talk_state();
    switch (talk_state) {
        case 0: {
            if (approach_linear(m_angle.y, angle_to_player, DEG(11.25)) == 0)
                return;
            if (g_current_sublevel == SUBLEVEL_PLAYROOM) {
                if ((g_save_block.file.file_flags & FILE_FLAG_PLAYROOM_TOAD_TALK_DONE) == 0)
                    g_save_block.file.file_flags |= FILE_FLAG_PLAYROOM_TOAD_TALK_DONE;
            }
            if (Audio::play_sub(NCS_BGM_KINOPIO, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(21.4), 1)
                == 0)
                return;
            {
                int z = m_pos.z;
                int y = m_pos.y + FX32_CONST(70);
                message_pos.x = m_pos.x;
                message_pos.y = y;
                message_pos.z = z;
            }
            player->show_message(*this, (s16)messageID, &message_pos, 0, 0);
            return;
        }
        case 1:
            return;
        default:
            break;
    }

    if (m_talk_finished == 0) {
        m_talk_finished = 1;
        if (mStarID != STAR_ID_NONE && is_star_collected_in_cur_level(mStarID) == 0) {
            if (count_stars() >= s_star_requirements[m_star_req_index]) {
                star_pos.x = m_pos.x;
                star_pos.y = m_pos.y;
                star_pos.z = m_pos.z;
                star_pos.y += FX32_CONST(200);
                dActor_c::spawn(ACTOR_STAR, mStarID | KINOPIO_STAR_PARAM_FLAG, star_pos, 0, m_area_id, -1);
                mMessageID++;
            }
        }
    }

    if (m_variant == 1 && is_cap_held_by_toad() != 0) {
        u32 id = m_cap_unique_id;
        if (id != 0) {
            dActor_c* found = dActor_c::find_with_id(id);
            if (found != 0) {
                found->mark_for_destruction();
                m_cap_unique_id = 0;
                spawn_sound_obj(1);
                {
                    u32 param = KINOPIO_CAP_TYPE_TAKEN;
                    param |= player->m_character << KINOPIO_CAP_CHARACTER_SHIFT;
                    dActor_c::spawn(ACTOR_OBJ_MARIO_CAP, param, player_pos, 0, m_area_id, -1);
                }
            }
        }
    }

    if (Audio::play_sub(NCS_BGM_KINOPIO, SOUND_VOLUME_MAX, 0, KINOPIO_BGM_RATE, 0) == 0)
        return;
    DialogMessage::end_talk();
    set_state(STATE_WAIT);
}

void daKinopio_c::st_talk_init()
{
    m_anm_model.set_anim((BCAFile*)g_kinopio_talk_anim_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
}

void daKinopio_c::st_idle_main()
{
    if ((m_collider.hit_flags & DCC_TOUCHED) == 0)
        return;

    void* actor = dActor_c::find_with_id(m_collider.other_owner);
    if (actor == 0)
        return;
    if (!is_player_actor((dActor_c*)actor))
        return;

    m_talk_player = (daPly_c*)actor;
    if (m_talk_player->start_talk(*this, 0) == 0)
        return;

    DialogMessage::prepare_talk();
    set_state(STATE_TALK);
}

void daKinopio_c::st_idle_init()
{
    m_anm_model.set_anim((BCAFile*)g_kinopio_idle_anim_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
}

void daKinopio_c::set_state(s32 state)
{
    m_state = state;
    s32 index = m_state;
    (this->*s_kinopio_states[index].m_init_slot)();
}

void daKinopio_c::run_state()
{
    s32 index = m_state;
    (this->*s_kinopio_states[index].main)();
}

void daKinopio_c::update_model_pose()
{
    Mat4x3* dst;
    dActor_c* actor;
    u32 id;
    FxVec3 cap_pos;

    matrix4_x3_from_rotation_y(&m_anm_model.mat4x3, m_angle.y);
    m_anm_model.mat4x3.t.x = m_pos.x >> 3;
    m_anm_model.mat4x3.t.y = (m_pos.y + FX32_CONST(4)) >> 3;
    m_anm_model.mat4x3.t.z = m_pos.z >> 3;

    g_scratch_mtx = m_anm_model.data.transforms[KINOPIO_HEAD_JOINT];
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_head_yaw);
    matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_head_pitch);
    m_anm_model.data.transforms[KINOPIO_HEAD_JOINT] = g_scratch_mtx;

    id = m_cap_unique_id;
    if (id != 0) {
        actor = dActor_c::find_with_id(id);
        if (actor != 0) {
            cap_pos.x = 0;
            cap_pos.y = 0;
            cap_pos.z = 0;
            dst = &m_anm_model.data.transforms[KINOPIO_HEAD_JOINT];
            MTX_Concat43(dst, &m_anm_model.mat4x3, &m_cap_transform);

            g_scratch_mtx = m_cap_transform;
            matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, 0, FX32_CONST(4), KINOPIO_CAP_OFFSET_Z);
            matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, -DEG(22.5), 0, 0);
            m_cap_transform = g_scratch_mtx;

            cap_pos.x = g_scratch_mtx.t.x;
            cap_pos.y = g_scratch_mtx.t.y;
            cap_pos.z = g_scratch_mtx.t.z;
            cap_pos.y <<= 3;
            cap_pos.x <<= 3;
            cap_pos.z <<= 3;
            actor->m_pos.x = cap_pos.x;
            actor->m_pos.y = cap_pos.y;
            actor->m_pos.z = cap_pos.z;
            actor->m_carry_matrix = &m_cap_transform;
        }
    }

    m_shadow_transform = g_identity_matrix4x3;
    m_shadow_transform.t.x = m_pos.x >> 3;
    m_shadow_transform.t.y = (m_pos.y - FX32_CONST(8)) >> 3;
    m_shadow_transform.t.z = m_pos.z >> 3;
    drop_shadow_rad_height(
            m_shadow_model, m_shadow_transform, FX32_CONST(80), FX32_CONST(100), KINOPIO_SHADOW_ALPHA
    );
}

int daKinopio_c::cleanup_resources()
{
    if (m_variant == 1) {
        g_mario_cap_model_file.release();
        g_luigi_cap_model_file.release();
        g_wario_cap_model_file.release();
    }
    g_kinopio_model_file.release();
    g_kinopio_idle_anim_file.release();
    g_kinopio_talk_anim_file.release();
    return 1;
}

int daKinopio_c::render()
{
    m_anm_model.dExtSimpleModel_c::render(0);
    return 1;
}

int daKinopio_c::behavior()
{
    run_state();
    m_anm_model.update_verts();

    daPly_c* player = closest_player();
    if (player != 0) {
        s32 threshold = FX32_CONST(250);
        if (g_current_sublevel == SUBLEVEL_PLAYROOM)
            threshold = FX32_CONST(500);

        FxVec3* psrc = &player->m_pos;
        FxVec3 player_pos;
        player_pos.x = psrc->x;
        player_pos.y = psrc->y;
        player_pos.z = psrc->z;

        s32 horz_dist = vec3_horz_dist(&m_pos, &player_pos);

        FxVec3 look_target;
        look_target.y = player_pos.y;
        look_target.x = player_pos.x;
        look_target.z = player_pos.z;
        look_target.y = player_pos.y + FX32_CONST(30);

        s16 yaw_to_player = vec3_horz_angle(&m_pos, &look_target);
        s16 pitch_to_player = vec3_vert_angle(&m_pos, &look_target);

        if (horz_dist < FX32_CONST(400))
            m_target_opacity = KINOPIO_OPACITY_FULL;
        else
            m_target_opacity = KINOPIO_OPACITY_FAR;

        if (horz_dist < threshold && angle_delta(yaw_to_player, m_angle.y) < DEG(67.5)) {
            m_head_yaw_target = (s16)(yaw_to_player - m_angle.y);
            m_head_pitch_target = pitch_to_player;
        } else if (g_current_sublevel != SUBLEVEL_PLAYROOM) {
            m_head_yaw_target = 0;
            m_head_pitch_target = 0;
        } else {
            approach_linear(m_angle.y, yaw_to_player, DEG(1.40625));
            m_head_yaw_target = 0;
            m_head_pitch_target = 0;
        }
    } else {
        m_target_opacity = KINOPIO_OPACITY_FAR;
    }

    {
        u32 id = m_cap_unique_id;
        if (id != 0) {
            if (dActor_c::find_with_id(id) != 0)
                m_target_opacity = KINOPIO_OPACITY_FULL;
        }
    }

    if (g_current_sublevel == SUBLEVEL_PLAYROOM)
        m_target_opacity = KINOPIO_OPACITY_FULL;

    approach_linear(m_head_yaw, m_head_yaw_target, KINOPIO_HEAD_YAW_STEP);
    approach_linear(m_head_pitch, m_head_pitch_target, DEG(1.40625));

    approach_linear2(m_opacity, m_target_opacity, KINOPIO_OPACITY_STEP);

    m_anm_model.advance();

    update_model_pose();

    m_anm_model.speed = FX32_ONE;

    m_anm_model.apply_opacity((u8)(m_opacity >> 3), 1);

    m_collider.clear();
    m_collider.refresh_frame();

    return 1;
}

int daKinopio_c::init_resources()
{
    FxVec3 obj_pos;
    dExtFrameCtrl_c::load_file(g_kinopio_idle_anim_file);
    dExtFrameCtrl_c::load_file(g_kinopio_talk_anim_file);
    m_anm_model.set_file(dExtSimpleModel_c::load_file(g_kinopio_model_file), 1, KINOPIO_POLYGON_ID);
    m_shadow_model.init_cylinder();
    m_collider.init(this, FX32_CONST(120), FX32_CONST(140), DCC_TOUCH | DCC_ENEMY | DCC_CHAR_PROJECTILE, 0);
    m_opacity = KINOPIO_OPACITY_FULL;
    m_target_opacity = KINOPIO_OPACITY_FULL;
    mMessageID = create_param;
    mStarID = (u8)m_angle.x;
    m_variant = (u8)(m_angle.x >> 8);
    if (mMessageID == KINOPIO_MSG_UNSET)
        mMessageID = 0;
    m_cap_unique_id = 0;
    if (m_variant == 1) {
        dExtSimpleModel_c::load_file(g_mario_cap_model_file);
        dExtSimpleModel_c::load_file(g_luigi_cap_model_file);
        dExtSimpleModel_c::load_file(g_wario_cap_model_file);
        if (is_cap_held_by_toad() != 0) {
            daPly_c* player = closest_player();
            if (player != 0) {
                u32 param = KINOPIO_CAP_TYPE_DORMANT;
                param |= player->m_character << KINOPIO_CAP_CHARACTER_SHIFT;
                dActor_c* spawned = dActor_c::spawn(ACTOR_OBJ_MARIO_CAP, param, m_pos, 0, m_area_id, -1);
                if (spawned != 0)
                    m_cap_unique_id = spawned->unique_id;
            }
        }
    }
    if (mStarID != STAR_ID_NONE) {
        u16 message = mMessageID;
        switch (message) {
            case KINOPIO_MSG_STAR_0:
                m_star_req_index = 0;
                break;
            case KINOPIO_MSG_STAR_1:
                m_star_req_index = 1;
                break;
            case KINOPIO_MSG_STAR_2:
                m_star_req_index = 2;
                break;
        }
        if (is_star_collected_in_cur_level(mStarID) != 0
            || count_stars() < s_star_requirements[m_star_req_index]) {
            mMessageID++;
        }
    }
    set_state(STATE_WAIT);
    obj_pos.x = m_pos.x;
    obj_pos.y = m_pos.y;
    obj_pos.z = m_pos.z;
    obj_pos.y = obj_pos.y + FX32_CONST(20);
    {
        dBgCh_Gnd ground;
        ground.set_obj_and_pos(obj_pos, 0);
        if (ground.detect_clsn())
            m_pos.y = ground.clsn_y;
    }
    return 1;
}

daKinopio_c* da_kinopio_c_class_init(void)
{
    return new daKinopio_c();
}

SpawnInfo<daKinopio_c> g_profile_kinopio
        = { da_kinopio_c_class_init, 0x00b9, 0x00ab, 0x00000003, 0x40000, 0x80000, 0x01000000, 0x01000000 };

daKinopio_c::MachineState s_kinopio_states[2] = {
    { &daKinopio_c::st_idle_init, &daKinopio_c::st_idle_main, "WAIT" },
    { &daKinopio_c::st_talk_init, &daKinopio_c::st_talk_main, "TALK" },
};
