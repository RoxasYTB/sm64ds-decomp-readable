enum DaDonketuCAssetId {
    ASSET_DONKETU_BMD = 0x02df,
    ASSET_DONKETU_DEAD_BCA = 0x02e0,
    ASSET_DONKETU_HIT_BCA = 0x02e1,
    ASSET_DONKETU_TURN_BCA = 0x02e2,
    ASSET_DONKETU_WALK_BCA = 0x02e3
};

#include "game/actors/enemy/bully.h"
#include "game/game_common.h"
#include "game/actors/boss/big_bully.h"
#include "game/game_decls.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define ACTOR_COIN 288

#define DONKETU_KILL_MODE 3
#define DONKETU_KILL_WITH_COINS 2
#define DONKETU_ROT_JITTER_MASK 0x3ff
#define DONKETU_COIN_SPAWN_PARAM 2
#define DONKETU_TURN_FRAMES 10
#define DONKETU_TURN_STEP 0x700
#define DONKETU_RUN_FRAMES 44
#define DONKETU_STEP_FRAME_1 4
#define DONKETU_STEP_FRAME_2 7

extern BullyResourceSet s_donketu_file_table;

daDonketu_c* da_donketu_c_class_init()
{
    return new daDonketu_c();
}

int daDonketu_c::init_resources()
{
    m_big_bully_id = 0;
    m_file_table = &s_donketu_file_table;
    return init_resources_common();
}

int daDonketu_c::behavior()
{
    int outcome = update_kill_by_invincible_char(m_with_mesh_clsn, m_anm_model, DONKETU_KILL_MODE);
    if (outcome != 0) {
        if (outcome == DONKETU_KILL_WITH_COINS) {
            FxVec3 pos(m_pos.x, m_pos.y + FX32_CONST(310), m_pos.z);
            u32 roll = random_int_internal(&g_actor_rng.value);
            int yrot = m_prev_angle.y + DEG(180) + ((roll >> 8) & DONKETU_ROT_JITTER_MASK);
            Vector316 rot;
            rot.x = 0;
            rot.z = 0;
            rot.y = yrot;

            dActor_c* coin = dActor_c::spawn(ACTOR_COIN, DONKETU_COIN_SPAWN_PARAM, pos, &rot, m_area_id, -1);
            if (coin) {
                coin->m_horz_speed = FX32_CONST(10);
                coin->m_speed.x = 0;
                coin->m_speed.y = FX32_CONST(80);
                coin->m_speed.z = 0;
            }
            daBDonketu_c* big_bully = (daBDonketu_c*)dActor_c::find_with_id(m_big_bully_id);
            if (big_bully)
                big_bully->m_num_bullies_killed++;
        }
        return 1;
    }
    return behavior_common();
}

void daDonketu_c::update_death_state()
{
    if (update_death_sink() == 0)
        return;
    int pz = m_pos.z;
    int py = m_pos.y + FX32_CONST(310);
    int px = m_pos.x;
    FxVec3 pos;
    pos.x = px;
    pos.y = py;
    pos.z = pz;
    u32 roll = random_int_internal(&g_actor_rng.value);
    Vector316 rot;
    s16 ang = (m_prev_angle.y + DEG(180) + ((roll >> 8) & DONKETU_ROT_JITTER_MASK));
    rot.x = 0;
    rot.z = 0;
    rot.y = ang;
    dActor_c* coin = dActor_c::spawn(ACTOR_COIN, DONKETU_COIN_SPAWN_PARAM, pos, &rot, m_area_id, -1);
    if (coin) {
        coin->m_horz_speed = FX32_CONST(10);
        coin->m_speed.x = 0;
        coin->m_speed.y = FX32_CONST(80);
        coin->m_speed.z = 0;
    }
    dActor_c* spawner = dActor_c::find_with_id(m_big_bully_id);
    if (spawner) {
        daBDonketu_c* big_bully = (daBDonketu_c*)spawner;
        big_bully->m_num_bullies_killed++;
    }
}

void daDonketu_c::update_run_state()
{
    if (m_state_timer < DONKETU_TURN_FRAMES) {
        m_horz_speed = 0;
        if (turn_toward_player(DONKETU_TURN_STEP))
            return;
        if (m_state_timer == DONKETU_TURN_FRAMES - 1)
            m_state_timer = 0;
    } else {
        m_horz_speed = FX32_CONST(15);
        if (m_state_timer > DONKETU_RUN_FRAMES)
            m_state_timer = 0;
    }
}

void daDonketu_c::play_step_sound()
{
    if (m_anm_model.will_hit_frame(DONKETU_STEP_FRAME_1) == 0) {
        if (m_anm_model.will_hit_frame(DONKETU_STEP_FRAME_2) == 0)
            return;
    }
    play_bank3_sound_at(NCS_SE_SCT_DON_WALK, &m_cam_space_pos);
}

void daDonketu_c::play_hit_sound()
{
    play_bank3_sound_at(NCS_SE_SCT_DON_HIT, &m_cam_space_pos);
}

void daDonketu_c::play_shell_hit_sound()
{
    play_bank3_sound_at(NCS_SE_SCT_DON_ATTACK, &m_cam_space_pos);
}

void daDonketu_c::play_death_sound()
{
    play_bank3_sound_at(NCS_SE_SCT_DON_FALL, &m_cam_space_pos);
}

ModelFileRef g_donketu_model_file(ASSET_DONKETU_BMD);
AnimationFileRef g_donketu_dead_animation_file(ASSET_DONKETU_DEAD_BCA);
AnimationFileRef g_donketu_hit_animation_file(ASSET_DONKETU_HIT_BCA);
AnimationFileRef g_donketu_turn_animation_file(ASSET_DONKETU_TURN_BCA);
AnimationFileRef g_donketu_walk_animation_file(ASSET_DONKETU_WALK_BCA);
