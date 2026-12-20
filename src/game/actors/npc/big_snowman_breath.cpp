#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"

#define SNM_BTH_TRY_SPAWN_TIMER_FRAMES 22

#define SNM_BTH_MSG_BEHAVIOR 0xbb

#define SNM_BTH_POS_SHIFT 3
#define SNM_BTH_CAP_SPAWN_PARAM 3
#define SNM_BTH_ANGLE_RANGE_MASK 0x1fff
#define SNM_BTH_TALK_STEP_WAIT_END 2
#define SNM_BTH_PARTICLE_PERIOD_MASK 7
#define SNM_BTH_PARTICLE_COUNT 50
#define SNM_BTH_GAME_MODE_CASTLE_FALL 2
#define SNM_BTH_START_POS_X 0x3fa770
#define SNM_BTH_START_POS_Z 0x46988e
#define SNM_BTH_START_ANGLE_Y 0x5d30
#pragma defer_codegen off

#include "game/actors/npc/big_snowman_breath.h"
#include "game/game_decls.h"
#include "engine/file/shared_file_ref.h"
#include "base_types.h"
#include "engine/model/model_simple.h"
#include "game/player/player_actor.h"
#include "engine/save/save_file.h"
#include "game/actor/spawn_params.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/course_random.h"
#include "audio/sound_player.h"
#include "audio/sound_ids.h"
#include "game/player/player_dialog_ids.h"

#define ACTOR_PLAYER 191
#define ACTOR_PENGUIN_DEFENDER 258
#define ACTOR_OBJ_MARIO_CAP 269

extern FxVec3 s_snowman_breath_origin;

extern "C" {
extern u8 g_game_mode;
extern ModelFileRef g_mario_cap_model_file;
extern ModelFileRef g_luigi_cap_model_file;
extern ModelFileRef g_wario_cap_model_file;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

daSnmBth_c::~daSnmBth_c()
{ }

SnowmanBreathPuff::~SnowmanBreathPuff()
{ }

void SnowmanBreathPuff::strike_player()
{
    u32 id = m_collider.other_owner;
    if (id == 0)
        return;
    dActor_c* actor = dActor_c::find_with_id(id);
    if (actor == 0)
        return;
    if (!is_player_actor(actor))
        return;
    ParticleFx::EffectSystem::new_simple(PTCL_SNOWMAN_BREATH_HIT, m_pos.x, m_pos.y, m_pos.z);

    daPly_c* player = (daPly_c*)actor;
    if (player->m_is_metal)
        return;
    if (player->m_is_mega)
        return;
    if (player->m_is_balloon)
        return;
    player->blow_away(m_angle_y);
    if (player->is_collecting_cap())
        return;
    if (player->m_has_wings)
        return;
    if (player->m_is_vanish)
        return;

    s32 angle = vec3_horz_angle(&s_snowman_breath_origin, &actor->m_pos);
    Vector316 rotation;
    rotation.x = 0;
    rotation.y = (s16)angle;
    rotation.z = 0;
    if (player->m_character != actor->create_param) {
        player->set_new_hat_character(player->m_character, 0, 0);
    } else {
        if (SaveImage::has_player_lost_cap())
            return;
        SaveImage::player_lose_cap();
    }

    FxVec3 spawn_pos;
    {
        s32 pos_x = m_pos.x;
        s32 pos_z = m_pos.z;
        s32 pos_y = m_pos.y + FX32_CONST(150);
        spawn_pos.x = pos_x;
        spawn_pos.y = pos_y;
        spawn_pos.z = pos_z;
    }
    dActor_c* cap = dActor_c::spawn(
            ACTOR_OBJ_MARIO_CAP,
            (actor->create_param << 8) | SNM_BTH_CAP_SPAWN_PARAM,
            spawn_pos,
            &rotation,
            0,
            -1
    );
    if (cap == 0)
        return;
    cap->m_speed.x = 0;
    cap->m_speed.y = FX32_CONST(20);
    cap->m_speed.z = 0;
    cap->m_horz_speed = FX32_CONST(28);
}

void SnowmanBreathPuff::check_snowman()
{
    dActor_c* snowman = dActor_c::find_with_actor_id(ACTOR_PENGUIN_DEFENDER, 0);
    s32 threshold = m_collider.radius + FX32_CONST(299);
    s32 distance = vec3_dist(&m_pos, &snowman->m_pos);
    if (distance >= threshold)
        return;
    ParticleFx::EffectSystem::new_simple(PTCL_SNOWMAN_BREATH_HIT, m_pos.x, m_pos.y, m_pos.z);
    m_timer = 0;
}

void SnowmanBreathPuff::update_position()
{
    matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle_y);
    matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_angle_x);
    matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, 0, 0, FX32_CONST(80));
    FxVec3 offset;
    offset.x = g_scratch_mtx.t.x;
    offset.y = g_scratch_mtx.t.y;
    offset.z = g_scratch_mtx.t.z;
    VEC_Add(&m_pos, &offset, &m_pos);
}

void SnowmanBreathPuff::render()
{
    if (m_timer == 0)
        return;
    mParticleID = ParticleFx::EffectSystem::New(mParticleID, PTCL_SNOWMAN_BREATH, m_pos.x, m_pos.y, m_pos.z, 0, 0);
}

void SnowmanBreathPuff::behavior()
{
    if (dec_if_above0_byte(&m_timer) == 0)
        return;
    update_position();
    check_snowman();
    strike_player();
    m_collider.pos = m_pos;
    m_collider.clear();
    m_collider.refresh_frame();
}

int SnowmanBreathPuff::try_spawn(daPly_c& player)
{
    s32 angle;
    if (m_timer != 0)
        return 0;
    m_pos = s_snowman_breath_origin;
    angle = vec3_horz_angle(&m_pos, &player.m_pos);
    if (angle > DEG(60.425))
        angle = DEG(60.425);
    if (angle < DEG(13.876))
        angle = DEG(13.876);
    {
        s32 random = random_int_internal(&g_actor_rng.value);
        m_angle_x = DEG(17.03);
        m_angle_y = (s16)(angle + ((random & SNM_BTH_ANGLE_RANGE_MASK) - DEG(22.5)));
    }
    m_angle_z = 0;
    m_timer = SNM_BTH_TRY_SPAWN_TIMER_FRAMES;
    return 1;
}

SnowmanBreathPuff::SnowmanBreathPuff()
{
    m_pos = s_snowman_breath_origin;
    m_collider.init(
            m_pos,
            FX32_CONST(50),
            FX32_CONST(40),
            DCC_CHAR_MOVEMENT | DCC_PLAYER_INTERACT,
            DCC_PLAYER_INTERACT
    );
    m_timer = 0;
}

int daSnmBth_c::is_player_in_range()
{
    daPly_c* player = closest_player();
    m_talk_player = player;

    FxVec3 player_pos;
    vec3_asr(&player_pos, &player->m_pos, SNM_BTH_POS_SHIFT);
    g_scratch_mtx = m_inv_model_mat;

    FxVec3 local_pos;
    MTX_MultVec43(&player_pos, &g_scratch_mtx, &local_pos);
    vec3_lsl_in_place(&local_pos, SNM_BTH_POS_SHIFT);

    if (local_pos.x >= -FX32_CONST(225) && local_pos.x <= FX32_CONST(225) && local_pos.y >= -FX32_CONST(5)
        && local_pos.y <= FX32_CONST(768) && local_pos.z >= -FX32_CONST(1072)
        && local_pos.z <= FX32_CONST(1072))
        return 1;
    return 0;
}

int daSnmBth_c::cleanup_resources()
{
    g_mario_cap_model_file.release();
    g_luigi_cap_model_file.release();
    g_wario_cap_model_file.release();
    return 1;
}

void daSnmBth_c::on_pending_destroy()
{ }

int daSnmBth_c::render()
{
    int b = g_game_mode;
    b = (b == SNM_BTH_GAME_MODE_CASTLE_FALL);
    if (b)
        return 1;
    {
        int i;
        for (i = 0; i < PARTICLE_NUM; i++) {
            m_particles[i].render();
        }
    }
    return 1;
}

int daSnmBth_c::behavior()
{
    int b;
    SnowmanBreathPuff* slot_base;
    u8* idx;
    FxVec3 pos;
    int i;
    SnowmanBreathPuff* slot;

    b = g_game_mode;
    b = (b == SNM_BTH_GAME_MODE_CASTLE_FALL);
    if (b) {
        return 1;
    }

    if (m_talk_done == 0) {
        switch (m_talk_state) {
            case 0:
                if (is_player_in_range() == 0) {
                    break;
                }
                if (m_talk_player->start_talk(*this, 1) == 0) {
                    break;
                }
                m_talk_state++;
                break;
            case 1:
                pos.x = m_pos.x;
                pos.y = m_pos.y;
                pos.z = m_pos.z;
                pos.y = pos.y + FX32_CONST(300);
                if (m_talk_player->show_message(*this, SNM_BTH_MSG_BEHAVIOR, &pos, 0, 0) == 0) {
                    break;
                }
                m_talk_state++;
                break;
            case SNM_BTH_TALK_STEP_WAIT_END:
                if (m_talk_player->get_talk_state() == PLAYER_TALK_NONE) {
                    m_talk_player->has_finished_talking();
                    m_talk_done = 1;
                }
                break;
        }
    } else {
        if (is_player_in_range() != 0) {
            m_talk_timer++;
            if ((m_talk_timer & SNM_BTH_PARTICLE_PERIOD_MASK) != 0) {
                slot_base = m_particles;
                idx = &m_next_particle;
                do {
                    slot = slot_base + m_next_particle;
                    b = slot->try_spawn(*m_talk_player);
                    *idx = *idx + 1;
                    *idx = *idx % SNM_BTH_PARTICLE_COUNT;
                } while (b == 0);
            }
            m_sound_handle = Audio::play_long(
                    m_sound_handle, NCS_SEQARC_SCENE, NCS_SE_SCL_HYK_BREATH, m_cam_space_pos, 0
            );
        }
    }

    slot = m_particles;
    i = 0;
    do {
        slot->behavior();
        i++;
        slot++;
    } while (i < PARTICLE_NUM);

    return 1;
}

int daSnmBth_c::init_resources()
{
    dExtSimpleModel_c::load_file(g_mario_cap_model_file);
    dExtSimpleModel_c::load_file(g_luigi_cap_model_file);
    dExtSimpleModel_c::load_file(g_wario_cap_model_file);
    m_pos.x = SNM_BTH_START_POS_X;
    m_pos.y = FX32_CONST(3250);
    m_pos.z = SNM_BTH_START_POS_Z;
    m_angle.y = SNM_BTH_START_ANGLE_Y;
    FxVec3 pos;
    vec3_asr(&pos, &m_pos, SNM_BTH_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, pos.x, pos.y, pos.z);
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_angle.y);
    MTX_Inverse43(&g_scratch_mtx, &g_scratch_mtx);
    m_inv_model_mat = g_scratch_mtx;
    return 1;
}

daSnmBth_c* da_snm_bth_c_class_init()
{
    return new daSnmBth_c();
}

FxVec3 s_snowman_breath_origin(0x27a52b, 0xdf2000, 0x2626bb);

extern "C" SpawnInfo<daSnmBth_c> g_profile_snowman_breath
        = { da_snm_bth_c_class_init, 0x113, 0x86, 0x00800002, 0, 0x3e8000, 0x1000000, 0x7d0000 };
