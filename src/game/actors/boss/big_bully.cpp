enum DaBDonketuCAssetId {
    ASSET_BOSS_DONKETU_BMD = 0x02de,
    ASSET_DONKETU_DEAD_BCA = 0x02e0,
    ASSET_DONKETU_HIT_BCA = 0x02e1,
    ASSET_DONKETU_TURN_BCA = 0x02e2,
    ASSET_DONKETU_WALK_BCA = 0x02e3
};

#include "game/actors/boss/big_bully.h"
#include "game/actors/enemy/bully.h"
#include "base_types.h"
#include "game/game_decls.h"
#include "engine/collision/terrain_query_ground.h"
#include "audio/sound_player.h"
#include "engine/file/shared_file_ref.h"
#include "nitro/fx/fx_trigonometry.h"

#define ACTOR_DONKETU 215

#define BDONKETU_PARAM_MASK 0xf
#define BDONKETU_PARAM_BYTE1 0xff00
#define BDONKETU_BYTE_MASK 0xff
#define BDONKETU_STAR_MARKER 2
#define BDONKETU_STAR_SPAWN_KIND 4
#define BDONKETU_STAR_PARAM_FLAG 0x40
#define BDONKETU_PARAM_WITH_BULLIES 0x100
#define BDONKETU_RING_RADIUS 500
#define BDONKETU_NUM_BULLIES 3
#define BDONKETU_ALL_BULLIES_DONE 0xff
#define BDONKETU_BOSS_PHASE 4
#define BDONKETU_TURN_FRAMES 10
#define BDONKETU_TURN_STEP 0x700
#define BDONKETU_RUN_FRAMES 0x23

extern BullyResourceSet s_b_donketu_file_table;

daBDonketu_c* da_b_donketu_c_class_init()
{
    return new daBDonketu_c();
}

int daBDonketu_c::init_resources()
{
    int result;

    m_file_table = &s_b_donketu_file_table;
    result = init_resources_common();
    mStarID = create_param & BDONKETU_PARAM_MASK;
    m_track_star_id = (s8)track_star(mStarID, BDONKETU_STAR_MARKER);
    m_secret_sound_counter = 0;

    if ((create_param & BDONKETU_PARAM_BYTE1) == BDONKETU_PARAM_WITH_BULLIES) {
        m_num_bullies_killed = 0;

        dBgCh_Gnd ground;
        FxVec3 spawn_pos;
        FxVec3 probe;
        int i;
        int ang;

        {
            int tz = m_pos.z;
            int ty = m_pos.y + FX32_CONST(50);
            int tx = m_pos.x;
            probe.x = tx;
            probe.y = ty;
            probe.z = tz;
        }
        ground.set_obj_and_pos(probe, this);

        if (ground.detect_clsn() != 0) {
            spawn_pos.y = ground.clsn_y;
        }

        i = 0;
        ang = 0;
        do {
            int idx = (u16)(s16)ang >> 4;
            dActor_c* spawned;

            spawn_pos.x = m_pos.x + FX_SinIdx(idx) * BDONKETU_RING_RADIUS - FX32_CONST(100);
            spawn_pos.z = m_pos.z - FX_CosIdx(idx) * BDONKETU_RING_RADIUS;

            spawned = dActor_c::spawn(ACTOR_DONKETU, -1, spawn_pos, (Vector316*)0, m_area_id, -1);
            if (spawned != 0) {
                ((daDonketu_c*)spawned)->m_big_bully_id = unique_id;
            } else {
                return 0;
            }

            i++;
            ang += DEG(120);
        } while (i < BDONKETU_NUM_BULLIES);
    } else {
        m_num_bullies_killed = BDONKETU_ALL_BULLIES_DONE;
    }
    return result;
}

int daBDonketu_c::behavior()
{
    u8 killed = m_num_bullies_killed;
    if (killed >= BDONKETU_BOSS_PHASE) {
        if (m_secret_sound_counter != 0) {
            if (Audio::play_secret_sound(this, &m_secret_sound_counter) != 0)
                m_secret_sound_counter = 0;
        }
        return behavior_common();
    }
    if (killed == BDONKETU_NUM_BULLIES) {
        int speed;
        int limit;
        if (Audio::play_secret_sound(this, &m_secret_sound_counter) != 0)
            m_secret_sound_counter = 0;
        speed = m_speed.y + m_vert_accel;
        limit = m_terminal_velocity;
        if (speed >= limit)
            limit = speed;
        m_speed.y = limit;
        m_pos.y = m_pos.y + m_speed.y;
        update_wm_clsn(m_with_mesh_clsn, 0);
        if (m_with_mesh_clsn.is_on_ground() != 0) {
            spawn_boss_landing_dust_here(0);
            m_num_bullies_killed++;
        }
        update_model_and_shadow();
    }
    return 1;
}

int daBDonketu_c::render()
{
    if (m_num_bullies_killed >= BDONKETU_NUM_BULLIES)
        m_anm_model.render(0);
    return 1;
}

void daBDonketu_c::update_death_state()
{
    int result = update_death_sink();
    if (result == 0)
        return;
    triple_poof_dust();
    FxVec3 pos;
    pos.x = m_pos.x;
    pos.y = m_pos.y;
    pos.z = m_pos.z;
    pos.y += FX32_CONST(100);
    untrack_and_spawn_star(
            m_track_star_id,
            (mStarID | BDONKETU_STAR_PARAM_FLAG) & BDONKETU_BYTE_MASK,
            pos,
            BDONKETU_STAR_SPAWN_KIND
    );
}

void daBDonketu_c::update_run_state()
{
    if (m_state_timer < BDONKETU_TURN_FRAMES) {
        m_horz_speed = 0;
        if (turn_toward_player(BDONKETU_TURN_STEP))
            return;
        if (m_state_timer == BDONKETU_TURN_FRAMES - 1)
            m_state_timer = 0;
    } else {
        m_horz_speed = FX32_CONST(20);
        if (m_state_timer > BDONKETU_RUN_FRAMES)
            m_state_timer = 0;
    }
}

ModelFileRef g_boss_donketu_model_file(ASSET_BOSS_DONKETU_BMD);
AnimationFileRef gda_b_donketu_donketu_dead_animation_file(ASSET_DONKETU_DEAD_BCA);
AnimationFileRef gda_b_donketu_donketu_hit_animation_file(ASSET_DONKETU_HIT_BCA);
AnimationFileRef gda_b_donketu_donketu_turn_animation_file(ASSET_DONKETU_TURN_BCA);
AnimationFileRef gda_b_donketu_donketu_walk_animation_file(ASSET_DONKETU_WALK_BCA);
