#pragma defer_codegen off

#define SNM_HED_STATE_CRY 0
#define SNM_HED_STATE_TALK 1
#define SNM_HED_STATE_JUMP_ON_BODY 2
#define SNM_HED_STATE_GIVE_STAR 3

#include "game/game_decls.h"
#include "game/actors/npc/big_snowman_head.h"
#include "game/actor/spawn_params.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/collision/terrain_query_ground.h"
#include "audio/sound_player.h"
#include "engine/math/approach.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "nitro/fx/fx_types.h"
#include "audio/sound_ids.h"
#include "game/player/player_dialog_ids.h"

#define MFLAG_CLIP_BEHAVIOR 0x1

#define ACTOR_STAR 178

#define SNM_HED_MSG_AFTER_STAR 0xb1
#define SNM_HED_MSG_TALK 0xaf
#define SNM_HED_PARAM_MASK 0xf
#define SNM_HED_STAR_PARAM_FLAG 0x40
#define SNM_HED_TURN_STEP 0x514
#define SNM_HED_JUMP_WAIT 120
#define SNM_HED_TALK_WAIT 150
#define SNM_HED_NUM_TEXTURE_SEQUENCES 2

struct BMDFile;
struct BTPFile;

enum BgSnmHedAssetId {
    ASSET_BIG_SNOWMAN_CRY_BTP = 0x02ae,
    ASSET_BIG_SNOWMAN_HEAD_BMD = 0x02af,
    ASSET_BIG_SNOWMAN_SMILE_BTP = 0x02b0
};

ModelFileRef g_bg_snm_hed_model_file(ASSET_BIG_SNOWMAN_HEAD_BMD);
TexPatternFileRef g_big_snowman_cry_texture_sequence_file(ASSET_BIG_SNOWMAN_CRY_BTP);
TexPatternFileRef g_big_snowman_smile_texture_sequence_file(ASSET_BIG_SNOWMAN_SMILE_BTP);

extern SharedFileRef* const s_big_snowman_texture_sequence_files[2] = {
    &g_big_snowman_cry_texture_sequence_file,
    &g_big_snowman_smile_texture_sequence_file,
};

daBgSnmHed_c::StateStep g_bg_snm_hed_states[4] = {
    { &daBgSnmHed_c::init_cry, &daBgSnmHed_c::update_cry },
    { &daBgSnmHed_c::init_talk, &daBgSnmHed_c::update_talk },
    { &daBgSnmHed_c::init_jump_on_body, &daBgSnmHed_c::update_jump_on_body },
    { &daBgSnmHed_c::init_give_star, &daBgSnmHed_c::update_give_star },
};

daBgSnmHed_c::~daBgSnmHed_c()
{ }

void daBgSnmHed_c::update_model()
{
    matrix4_x3_from_rotation_y(&m_model.mat4x3, m_angle.y);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = (m_pos.y + FX32_CONST(150)) >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
}

int daBgSnmHed_c::update_give_star()
{
    FxVec3 pos;
    pos.x = m_pos.x;
    pos.y = m_pos.y;
    pos.z = m_pos.z;
    pos.y += FX32_CONST(450);

    switch (m_substate) {
        case 0:
            m_talk_player = closest_player();
            if (vec3_horz_dist(&m_pos, &m_talk_player->m_pos) < FX32_CONST(280)) {
                if (m_talk_player->start_talk(*this, true))
                    m_substate++;
            }
            break;
        case 1:
            if (m_talk_player->show_message(*this, SNM_HED_MSG_AFTER_STAR, &pos, 0, 2))
                m_substate++;
            break;
        case 2:
            if (m_talk_player->get_talk_state() == PLAYER_TALK_NONE) {
                u8 star_id = create_param & SNM_HED_PARAM_MASK;
                spawn(ACTOR_STAR, star_id | SNM_HED_STAR_PARAM_FLAG, m_pos, 0, m_area_id, -1);
                m_substate++;
            }
            break;
    }
    m_texture_sequence.advance();
    approach_linear(m_angle.y, DEG(-90), SNM_HED_TURN_STEP);
    m_pos.y = -FX32_CONST(957.515625);
    return 1;
}

int daBgSnmHed_c::init_give_star()
{
    m_texture_sequence.set_file(
            *(BTPFile*)g_big_snowman_smile_texture_sequence_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
    );
    m_vert_accel = 0;
    m_terminal_velocity = 0;
    m_substate = 0;
    m_state_value = SNM_HED_STATE_GIVE_STAR;
    return 1;
}

int daBgSnmHed_c::update_jump_on_body()
{
    FxVec3 pos;
    switch (m_substate) {
        case 0:
            update_pos(&m_cylinder);
            if (m_speed.y < 0 && m_pos.y < -FX32_CONST(957.515625)) {
                pos.x = m_pos.x;
                pos.y = m_pos.y;
                pos.z = m_pos.z;
                earthquake(pos, FX32_CONST(1500));
                play_bank3_sound_at(NCS_SE_SCT_GYK_LAND, &m_cam_space_pos);
                ParticleFx::EffectSystem::new_simple(PTCL_BIG_SNOWMAN_HEAD_LAND_A, m_pos.x, m_pos.y, m_pos.z);
                ParticleFx::EffectSystem::new_simple(PTCL_BIG_SNOWMAN_HEAD_LAND_B, m_pos.x, m_pos.y, m_pos.z);
                Audio::play_sub(NCS_BGM_NAZO, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(21.4), 0);
                m_substate++;
            }
            break;
        case 1:
            if (dec_if_above0_byte(&m_state_timer) == 0) {
                Audio::play_sub(NCS_BGM_NAZO, SOUND_VOLUME_MAX, 0, FX32_CONST(21.4), 0);
                set_state(SNM_HED_STATE_GIVE_STAR);
            }
            break;
    }
    return 1;
}

int daBgSnmHed_c::init_jump_on_body()
{
    m_flags &= ~MFLAG_CLIP_BEHAVIOR;
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    m_speed.y = FX32_CONST(45);
    m_state_timer = SNM_HED_JUMP_WAIT;
    m_substate = 0;
    m_state_value = SNM_HED_STATE_JUMP_ON_BODY;
    return 1;
}

int daBgSnmHed_c::update_talk()
{
    switch (m_substate) {
        case 0: {
            short angle = vec3_horz_angle(&m_pos, &m_talk_player->m_pos);
            if (approach_linear(m_angle.y, angle, SNM_HED_TURN_STEP)) {
                FxVec3 pos;
                pos.x = m_pos.x;
                pos.y = m_pos.y;
                pos.z = m_pos.z;
                pos.y += FX32_CONST(250);
                if (m_talk_player->show_message(*this, SNM_HED_MSG_TALK, &pos, 0, 0))
                    m_substate++;
            }
            break;
        }
        case 1:
            if (m_talk_player->get_talk_state() == PLAYER_TALK_NONE)
                set_state(SNM_HED_STATE_CRY);
            break;
    }
    return 1;
}

int daBgSnmHed_c::init_talk()
{
    m_substate = 0;
    m_state_timer = SNM_HED_TALK_WAIT;
    m_state_value = SNM_HED_STATE_TALK;
    return 1;
}

int daBgSnmHed_c::update_cry()
{
    approach_linear(m_angle.y, DEG(-90), SNM_HED_TURN_STEP);
    m_texture_sequence.advance();
    if (m_body_arriving) {
        set_state(SNM_HED_STATE_JUMP_ON_BODY);
        return 1;
    }
    if (dec_if_above0_byte(&m_state_timer) == 0) {
        daPly_c* player = closest_player();
        if (vec3_horz_dist(&m_pos, &player->m_pos) < FX32_CONST(280)
            && player->start_talk(*this, true) != 0) {
            m_talk_player = player;
            set_state(SNM_HED_STATE_TALK);
        }
    }
    return 1;
}

int daBgSnmHed_c::init_cry()
{
    m_texture_sequence.set_file(
            *(BTPFile*)g_big_snowman_cry_texture_sequence_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
    );
    m_vert_accel = 0;
    m_terminal_velocity = 0;
    m_state_value = SNM_HED_STATE_CRY;
    return 1;
}

void daBgSnmHed_c::call_state_behavior()
{
    (this->*m_state->m_behavior_slot)();
}

void daBgSnmHed_c::call_state_init()
{
    (this->*m_state->m_init_slot)();
}

void daBgSnmHed_c::set_state(int state)
{
    m_state = &g_bg_snm_hed_states[state];
    call_state_init();
}

int daBgSnmHed_c::cleanup_resources()
{
    g_bg_snm_hed_model_file.release();
    int i = 0;
    do {
        s_big_snowman_texture_sequence_files[i]->release();
        i++;
    } while (i < SNM_HED_NUM_TEXTURE_SEQUENCES);
    return 1;
}

void daBgSnmHed_c::on_pending_destroy()
{ }

int daBgSnmHed_c::render()
{
    m_texture_sequence.refresh_frame(m_model.data);
    m_model.render(&m_scale);
    return 1;
}

int daBgSnmHed_c::behavior()
{
    call_state_behavior();
    m_cylinder.clear();
    m_cylinder.refresh_frame();
    update_model();
    return 1;
}

int daBgSnmHed_c::init_resources()
{
    struct FxVec3 pos;
    int i;

    m_model.set_file(dExtSimpleModel_c::load_file(g_bg_snm_hed_model_file), 1, -1);

    for (i = 0; i < SNM_HED_NUM_TEXTURE_SEQUENCES; i++) {
        SharedFileRef* tex = s_big_snowman_texture_sequence_files[i];
        dExtAnmTexPat_c::load_file(*tex);
        dExtAnmTexPat_c::prepare(*(BMDFile*)g_bg_snm_hed_model_file.file_ptr, *(BTPFile*)tex->file_ptr);
    }

    m_cylinder.init(this, FX32_CONST(150), FX32_CONST(300), DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT, 0);
    m_scale.x = FX32_CONST(1.5);
    m_scale.y = FX32_CONST(1.5);
    m_scale.z = FX32_CONST(1.5);
    m_with_mesh_clsn.init(this, FX32_CONST(150), FX32_CONST(150), 0, 0);

    pos.x = m_pos.x;
    pos.y = m_pos.y;
    pos.z = m_pos.z;
    pos.y += FX32_CONST(20);
    dBgCh_Gnd ground;
    ground.set_obj_and_pos(pos, 0);
    if (ground.detect_clsn() != 0)
        m_pos.y = ground.clsn_y;
    else
        m_pos.y = pos.y;

    set_state(SNM_HED_STATE_CRY);
    update_model();
    return 1;
}

daBgSnmHed_c* da_bg_snm_hed_c_class_init()
{
    return new daBgSnmHed_c();
}

SpawnInfo<daBgSnmHed_c> g_profile_big_snowman_head
        = { da_bg_snm_hed_c_class_init, 0x0111, 0x0084, 3, 0x96000, 0x96000, 0x01194000, 0x00bb8000 };
