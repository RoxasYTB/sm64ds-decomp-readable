enum DaObjTboxCAssetId {
    ASSET_T_BOX_BMD = 0x04a6,
    ASSET_T_BOX_OPEN_BCA = 0x04a7
};
#define OBJ_TBOX_ACTOR_PLAYER 0xbf
#define OBJ_TBOX_REVEAL_FRAME 0x14
#define OBJ_TBOX_STAR_HOW_TO_SPAWN 4

#include "game/actors/object/treasure_chest.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define OBJ_TBOX_STAR_MARKER_TYPE 2

#define OBJ_TBOX_STATE0_STATE_TIMER_FRAMES_LIMIT 88
#define OBJ_TBOX_STATE0_STATE_TIMER_FRAMES 90
#define OBJ_TBOX_INIT_STATE1_STATE_TIMER_FRAMES 45

#define MFLAG_CLIP_BEHAVIOR 0x1

enum DaObjTboxCActorId {
    ACTOR_TREASURE_BOX = 13,
    ACTOR_OBJ_ABUKU = 291,
};

extern "C" {
s32 angle_delta(s32 a, s32 b);
}
void play_bank3_sound_at_position(u32 code, const FxVec3* pos);

extern daObjTbox_c::state_func s_tbox_states[][2];
extern ModelFileRef g_t_box_model_file;
extern AnimationFileRef g_t_box_open_animation_file;
extern ModelFileRef g_number_model_file;
extern ModelFileRef g_abuku_model_file;

daObjTbox_c* da_obj_tbox_c_class_init()
{
    return new daObjTbox_c();
}

int daObjTbox_c::init_resources()
{
    dExtSimpleModel_c::load_file(g_number_model_file);
    dExtSimpleModel_c::load_file(g_abuku_model_file);
    m_anm_model.set_file(dExtSimpleModel_c::load_file(g_t_box_model_file), 1, -1);
    m_anm_model.set_anim(
            dExtFrameCtrl_c::load_file(g_t_box_open_animation_file), ANIM_PLAY_ONCE, FX32_ONE, 0
    );
    m_cylinder.init(this, FX32_CONST(150), FX32_CONST(150), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0);
    update_model_transform();
    m_order = create_param;
    mStarID = create_param >> 8;
    if (mStarID != STAR_ID_NONE) {
        m_tracked_star_id = track_star(mStarID, OBJ_TBOX_STAR_MARKER_TYPE);
    }
    return 1;
}

int daObjTbox_c::behavior()
{
    call_state_behavior();
    m_cylinder.clear();
    m_cylinder.refresh_frame();
    return 1;
}

int daObjTbox_c::render()
{
    m_anm_model.render(0);
    return 1;
}

int daObjTbox_c::cleanup_resources()
{
    g_t_box_model_file.release();
    g_t_box_open_animation_file.release();
    g_number_model_file.release();
    g_abuku_model_file.release();
    return 1;
}

void daObjTbox_c::call_state_behavior()
{
    s32 index = m_state;
    (this->*s_tbox_states[index][1])();
}

#define TBOX_STATE_CLOSED 0
#define TBOX_STATE_OPENING 1
#define TBOX_STATE_OPEN 2

void daObjTbox_c::set_state(s32 state)
{
    m_state = state;
    s32 index = m_state;
    (this->*s_tbox_states[index][0])();
}

void daObjTbox_c::init_state0()
{
    m_anm_model.curr_frame = 0;
}

void daObjTbox_c::state0()
{
    dec_if_above0_short(&m_state_timer);

    if (m_state_timer == OBJ_TBOX_STATE0_STATE_TIMER_FRAMES_LIMIT)
        sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);

    u32 id = m_cylinder.other_owner;
    if (id == 0)
        return;
    if (m_state_timer != 0)
        return;

    daPly_c* player = (daPly_c*)find_with_id(id);
    if (player == 0)
        return;

    int isPlayer = player->actor_id_value;
    isPlayer = isPlayer == OBJ_TBOX_ACTOR_PLAYER;
    if (isPlayer != false) {
        FxVec3* player_pos_ptr = &player->m_pos;
        FxVec3 player_pos;
        player_pos.x = player_pos_ptr->x;
        player_pos.y = player_pos_ptr->y;
        player_pos.z = player_pos_ptr->z;
        if (angle_delta(vec3_horz_angle(&m_pos, &player_pos), m_angle.y) < DEG(90)) {
            int open_count = 0;
            int chest_count = 0;
            dActor_c* chest = find_with_actor_id(ACTOR_TREASURE_BOX, 0);
            while (chest != 0) {
                chest_count++;
                if (chest != this) {
                    s32 other_state = ((daObjTbox_c*)chest)->m_state;
                    int is_open = 1;
                    if (other_state != TBOX_STATE_OPENING) {
                        if (other_state != TBOX_STATE_OPEN)
                            is_open = 0;
                    }
                    if (is_open != 0)
                        open_count++;
                }
                chest = find_with_actor_id(ACTOR_TREASURE_BOX, chest);
            }

            if (open_count + 1 == m_order) {
                if (chest_count == m_order) {
                    spawn_sound_obj(0);
                    m_is_last_chest = 1;
                } else {
                    sound_play_bank2_2_d(NCS_SE_SYS_CORRECT_CHIME);
                }
                if (player->m_is_underwater != 0)
                    play_bank3_sound_at_position(NCS_SE_SCT_BOXOPEN_WATER, &m_cam_space_pos);
                else
                    play_bank3_sound_at_position(NCS_SE_SCT_BOXOPEN, &m_cam_space_pos);
                set_state(TBOX_STATE_OPENING);
            } else {
                m_state_timer = OBJ_TBOX_STATE0_STATE_TIMER_FRAMES;
                if (player->m_is_metal != 0)
                    player->shock(0);
                else
                    player->shock(1);

                for (;;) {
                    chest = find_with_actor_id(ACTOR_TREASURE_BOX, chest);
                    if (chest == 0)
                        break;
                    if (chest != this)
                        ((daObjTbox_c*)chest)->set_state(TBOX_STATE_CLOSED);
                }
            }
        }
    }
}

void daObjTbox_c::init_state1()
{
    if (m_is_last_chest != 0)
        m_state_timer = OBJ_TBOX_INIT_STATE1_STATE_TIMER_FRAMES;

    m_flags &= ~MFLAG_CLIP_BEHAVIOR;
}

void daObjTbox_c::state1()
{
    m_anm_model.advance();
    if (((u32)(m_anm_model.curr_frame << 4) >> 0x10) == OBJ_TBOX_REVEAL_FRAME) {
        daPly_c* player = closest_player();

        FxVec3 spawn_pos;
        spawn_pos.x = m_pos.x;
        spawn_pos.y = m_pos.y;
        spawn_pos.z = m_pos.z;
        spawn_pos.y += FX32_CONST(200);

        if (m_is_last_chest == 0) {
            FxVec3 number_pos;
            number_pos.x = spawn_pos.x;
            number_pos.y = spawn_pos.y;
            number_pos.z = spawn_pos.z;
            spawn_number(number_pos, m_order, false, 0, 0);
        }

        if (player->m_is_underwater != 0) {
            dActor_c* bubble = dActor_c::spawn(ACTOR_OBJ_ABUKU, 0, spawn_pos, 0, m_area_id, -1);
            bubble->m_speed.x = 0;
            bubble->m_speed.y = FX32_CONST(0.5);
            bubble->m_speed.z = 0;
        }
    }

    if (m_anm_model.finished() != 0)
        set_state(TBOX_STATE_OPEN);
}

void daObjTbox_c::init_state2()
{
    if (m_is_last_chest == 0)
        m_flags |= MFLAG_CLIP_BEHAVIOR;
}

void daObjTbox_c::state2()
{
    if (m_is_last_chest == 0)
        return;
    if (m_state_timer == 0)
        return;
    if (dec_if_above0_short(&m_state_timer) != 0)
        return;

    if (mStarID != STAR_ID_NONE) {
        FxVec3 spawn_pos;
        spawn_pos.x = m_pos.x;
        spawn_pos.y = m_pos.y;
        spawn_pos.z = m_pos.z;
        spawn_pos.y += FX32_CONST(200);
        untrack_and_spawn_star(m_tracked_star_id, mStarID, spawn_pos, OBJ_TBOX_STAR_HOW_TO_SPAWN);
    }

    m_flags |= MFLAG_CLIP_BEHAVIOR;
}

void daObjTbox_c::update_model_transform()
{
    matrix4_x3_from_rotation_y(&m_anm_model.mat4x3, m_angle.y);
    m_anm_model.mat4x3.t.x = m_pos.x >> 3;
    m_anm_model.mat4x3.t.y = m_pos.y >> 3;
    m_anm_model.mat4x3.t.z = m_pos.z >> 3;
}

ModelFileRef g_t_box_model_file(ASSET_T_BOX_BMD);
AnimationFileRef g_t_box_open_animation_file(ASSET_T_BOX_OPEN_BCA);

daObjTbox_c::state_func s_tbox_states[3][2] = {
    { &daObjTbox_c::init_state0, &daObjTbox_c::state0 },
    { &daObjTbox_c::init_state1, &daObjTbox_c::state1 },
    { &daObjTbox_c::init_state2, &daObjTbox_c::state2 },
};
