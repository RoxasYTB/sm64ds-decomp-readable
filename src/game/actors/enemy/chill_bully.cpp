enum DAIDonketuAssetId {
    ASSET_ICE_DONKETU_BMD = 0x02e4,
    ASSET_ICE_DONKETU_DEAD_BCA = 0x02e5,
    ASSET_ICE_DONKETU_HIT_BCA = 0x02e6,
    ASSET_ICE_DONKETU_TURN_BCA = 0x02e7,
    ASSET_ICE_DONKETU_WALK_BCA = 0x02e8
};

#include "game/actors/enemy/chill_bully.h"
#include "engine/file/shared_file_ref.h"

#define I_DONKETU_STAR_MARKER_TYPE 2
#define I_DONKETU_KILL_MODE 0
#define I_DONKETU_KILL_POOFS 2
#define I_DONKETU_STAR_PARAM_FLAG 0x40
#define I_DONKETU_BYTE_MASK 0xff
#define I_DONKETU_STAR_SPAWN_HOW 4
#define I_DONKETU_WINDUP_FRAMES 10
#define I_DONKETU_WINDUP_TURN_STEP 0x700
#define I_DONKETU_RUN_FRAMES 36

#define I_DONKETU_STAR_IDX_PARAM_MASK 0xf

extern BullyResourceSet s_i_donketu_file_table;

daIDonketu_c* da_i_donketu_c_class_init(void)
{
    return new daIDonketu_c();
}

int daIDonketu_c::init_resources()
{
    m_file_table = &s_i_donketu_file_table;
    int r = init_resources_common();
    m_star_idx = create_param & I_DONKETU_STAR_IDX_PARAM_MASK;
    m_star_slot = track_star(m_star_idx, I_DONKETU_STAR_MARKER_TYPE);
    return r;
}

int daIDonketu_c::behavior()
{
    int r = update_kill_by_invincible_char(m_with_mesh_clsn, m_anm_model, I_DONKETU_KILL_MODE);
    if (r != 0) {
        if (r == I_DONKETU_KILL_POOFS) {
            FxVec3 v;
            triple_poof_dust();
            v.x = m_pos.x;
            v.y = m_pos.y;
            v.z = m_pos.z;
            v.y = v.y + FX32_CONST(100);
            untrack_and_spawn_star(
                    m_star_slot,
                    (m_star_idx | I_DONKETU_STAR_PARAM_FLAG) & I_DONKETU_BYTE_MASK,
                    v,
                    I_DONKETU_STAR_SPAWN_HOW
            );
            mark_for_destruction();
        }
        return 1;
    }
    return behavior_common();
}

void daIDonketu_c::update_death_state()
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
            m_star_slot,
            (m_star_idx | I_DONKETU_STAR_PARAM_FLAG) & I_DONKETU_BYTE_MASK,
            pos,
            I_DONKETU_STAR_SPAWN_HOW
    );
}

void daIDonketu_c::update_run_state()
{
    if (m_state_timer < I_DONKETU_WINDUP_FRAMES) {
        m_horz_speed = 0;
        if (turn_toward_player(I_DONKETU_WINDUP_TURN_STEP))
            return;
        if (m_state_timer == I_DONKETU_WINDUP_FRAMES - 1)
            m_state_timer = 0;
    } else {
        m_horz_speed = FX32_CONST(20);
        if (m_state_timer > I_DONKETU_RUN_FRAMES - 1)
            m_state_timer = 0;
    }
}

ModelFileRef g_ice_donketu_model_file(ASSET_ICE_DONKETU_BMD);
AnimationFileRef g_ice_donketu_dead_animation_file(ASSET_ICE_DONKETU_DEAD_BCA);
AnimationFileRef g_ice_donketu_hit_animation_file(ASSET_ICE_DONKETU_HIT_BCA);
AnimationFileRef g_ice_donketu_turn_animation_file(ASSET_ICE_DONKETU_TURN_BCA);
AnimationFileRef g_ice_donketu_walk_animation_file(ASSET_ICE_DONKETU_WALK_BCA);

BullyResourceSet s_i_donketu_file_table = {
    { &g_ice_donketu_model_file,
      &g_ice_donketu_dead_animation_file,
      &g_ice_donketu_hit_animation_file,
      &g_ice_donketu_turn_animation_file,
      &g_ice_donketu_walk_animation_file },
    0x5a000,
    0xaa000,
    0x2800,
    0,
    0x78000,
    0xa0000,
    0x5000,
    121,
};
